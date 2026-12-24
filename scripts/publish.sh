#!/bin/bash
# Publishes the Mac version, start to finish: builds and signs it as Xcode's Archive does, has Apple notarize it, makes the disk image,
# puts the release on GitHub and points the Homebrew cask at it. From then on the app offers the version to everybody who has it.
# The browser version needs none of this: GitHub Pages follows every push to main.
#   scripts/publish.sh           all of it. If it stops halfway, run it again and it goes on from there
#   scripts/publish.sh --try     only see that it builds and signs, and make a disk image to look at. Nothing leaves this Mac
#   scripts/publish.sh --image <app> <file.dmg>     only the disk image
# It needs Xcode, signed in to the developer account (team UYU5FM4LQ4), and GitHub's command line tool, gh, signed in. The keys stay in
# that account, so nobody else can do this, and nothing in this repository has to be kept secret.
set -euo pipefail
cd "$(dirname "$0")/.."
REPO=emkey1/starkindler ID=io.github.emkey1.Starkindler TEAM=UYU5FM4LQ4 MODE=${1:-}
say() { printf '%s\n' "$@"; }; die() { printf '%s\n' "$@" >&2; exit 1; }
[ "$(uname)" = Darwin ] || die "This needs a Mac with Xcode."
V=$(sed -n 's/.*GAME_VERSION "\(.*\)".*/\1/p' src/version.h); P=$(plutil -extract CFBundleShortVersionString raw -o - mac/Info.plist); C=$(sed -n 's/^## //p' CHANGELOG.md | head -1)
[ "$V" = "$P" ] && [ "$V" = "$C" ] || die "The version is $V in src/version.h, $P in mac/Info.plist and $C in CHANGELOG.md. Make them agree first."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT

# ---- the disk image: the game and the Applications folder side by side, on a picture that says what to do
eject() { diskutil eject "$1" > /dev/null 2>&1 || { diskutil unmountDisk force "$1" > /dev/null 2>&1; diskutil eject "$1" > /dev/null 2>&1 || true; }; }
image() { # image <app> <file.dmg>
  local app=${1%/} out=$2 rw=$T/rw.dmg vol="Starkindler $V" dev mb; local at="/Volumes/$vol"; mb=$(( $(du -sm "$app" | cut -f1) + 20 )); rm -f "$rw" "$out"; mkdir -p "$(dirname "$out")"
  if [ -e "$at" ]; then diskutil info "$at" 2> /dev/null | grep "Disk Image" > /dev/null || die "\"$at\" is in use by something else. Eject it first."; eject "$at"; fi
  if diskutil image create blank --fs None --format RAW --size "${mb}m" "$rw" > /dev/null 2>&1; then # macOS 26 and later. HFS+, because the window's settings are written for it
    dev=$(diskutil image attach --noMount "$rw" | awk 'NR == 1 { print $1 }'); case $dev in /dev/disk*) ;; *) die "The new disk image could not be attached.";; esac
    newfs_hfs -v "$vol" "$dev" > /dev/null; eject "$dev"; diskutil image attach --nobrowse "$rw" > /dev/null; [ -d "$at" ] || die "The new disk image did not appear in /Volumes."
  else hdiutil create -quiet -size "${mb}m" -fs HFS+ -volname "$vol" -layout NONE "$rw"; hdiutil attach -quiet -nobrowse -noautoopen -mountpoint "$at" "$rw"; fi
  if ditto "$app" "$at/Starkindler.app" && ln -s /Applications "$at/Applications" && swift scripts/dmg-layout.swift "$at" assets/Starkindler.icns mac/dmg > "$T/layout.log" 2>&1 && SetFile -a C "$at"; then rm -rf "$at/.fseventsd"; eject "$at"; else cat "$T/layout.log" >&2 || true; eject "$at"; die "The disk image could not be laid out."; fi
  diskutil image create from --format UDZO "$rw" "$out" > /dev/null 2> "$T/squeeze.log" || hdiutil convert -quiet "$rw" -format UDZO -o "$out" || { cat "$T/squeeze.log" >&2; die "The disk image could not be made."; }
  if security find-identity -v -p codesigning | grep "Developer ID Application" > /dev/null; then codesign --force --timestamp --sign "Developer ID Application" "$out"; fi # the app inside carries the notarization; this is a courtesy
}
if [ "$MODE" = --image ]; then [ $# = 3 ] || die "scripts/publish.sh --image <app> <file.dmg>"; image "$2" "$3"; say "$3"; exit 0; fi

# ---- the app, archived as Xcode does it, for Apple silicon and Intel
python3 tools/make_xcodeproj.py --check > /dev/null || die "The Xcode project is out of date. Run tools/make_xcodeproj.py and commit it."
archive() { say "Building Starkindler $V..."; xcodebuild -project Xcode/Starkindler.xcodeproj -scheme Starkindler -configuration Release -destination "generic/platform=macOS" -archivePath "$1" -allowProvisioningUpdates archive > "$T/archive.log" 2>&1 || { grep -m5 "error:" "$T/archive.log" >&2 || tail -30 "$T/archive.log" >&2; die "It did not build. Everything Xcode said is above."; }; }
if [ "$MODE" = --try ]; then
  archive "$T/try.xcarchive"; app="$T/try.xcarchive/Products/Applications/Starkindler.app"; codesign --verify --strict "$app"; say "It builds, for $(lipo -archs "$app/Contents/MacOS/Starkindler"), signed by $(codesign -dvv "$app" 2>&1 | sed -n 's/^Authority=//p' | head -1)."
  image "$app" "dist/try/Starkindler-$V.dmg"; say "A disk image to look at, for your own Macs only: dist/try/Starkindler-$V.dmg"; exit 0
fi
[ -z "$MODE" ] || die "scripts/publish.sh, or scripts/publish.sh --try"

command -v gh > /dev/null || die "Install GitHub's command line tool first: brew install gh, then gh auth login."; gh auth status > /dev/null 2>&1 || die "Sign in to GitHub first: gh auth login."
[ -z "$(git status --porcelain)" ] || die "There are changes that are not committed. A release comes from a commit."
git fetch -q origin main; COMMIT=$(git rev-parse HEAD); [ "$COMMIT" = "$(git rev-parse origin/main)" ] || die "This is not the main that is on GitHub. Run git pull first (or git push, if you have commits of your own)."
W=build/publish/$V; DMG=dist/Starkindler-$V.dmg; [ "$(cat "$W/commit" 2> /dev/null)" = "$COMMIT" ] || { rm -rf "$W" "$DMG"; mkdir -p "$W"; echo "$COMMIT" > "$W/commit"; } # how far it got, for this commit
URL=https://github.com/$REPO/releases/download/v$V/Starkindler-$V.dmg; out() { gh release view "v$V" -R $REPO --json assets --jq '.assets[].name' 2> /dev/null; }

if ! out | grep -x "Starkindler-$V.dmg" > /dev/null; then
  if [ ! -f "$DMG" ]; then
    A=$(cat "$W/archive" 2> /dev/null || true); if [ ! -d "$A" ]; then A="$HOME/Library/Developer/Xcode/Archives/$(date +%Y-%m-%d)/Starkindler $V $(date +%H.%M.%S).xcarchive"; archive "$A"; echo "$A" > "$W/archive"; rm -f "$W/sent"; fi
    if [ ! -f "$W/sent" ]; then
      say "Sending it to Apple to be notarized..."; cat > "$T/how.plist" <<X
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>method</key><string>developer-id</string><key>destination</key><string>upload</string><key>teamID</key><string>$TEAM</string><key>signingStyle</key><string>automatic</string></dict></plist>
X
      xcodebuild -exportArchive -archivePath "$A" -exportOptionsPlist "$T/how.plist" -exportPath "$T/sent" -allowProvisioningUpdates > "$T/send.log" 2>&1 || { tail -30 "$T/send.log" >&2; die "Apple did not take it. Everything Xcode said is above."; }; touch "$W/sent"
    fi
    say "Waiting for Apple. This usually takes a few minutes..."; n=0; until rm -rf "$T/app"; xcodebuild -exportNotarizedApp -archivePath "$A" -exportPath "$T/app" > "$T/wait.log" 2>&1; do n=$((n + 1)); [ $n -lt "${PATIENCE:-80}" ] || { tail -5 "$T/wait.log" >&2; die "Apple is taking its time. Xcode's Organizer (Window menu) shows how it stands. Run this again later: it goes on from here."; }; sleep "${PAUSE:-30}"; done
    app=$T/app/Starkindler.app; RULE=$(sed -n 's/.*std::string rule = "\(.*\)"; .*/\1/p' mac/update.h | sed 's/\\"/"/g'); codesign --verify --deep --strict "-R=$RULE" "$app" || die "The app is not signed the way its own updater expects."; spctl --assess --type execute "$app" || die "macOS does not accept the app."
    [ "$(plutil -extract CFBundleShortVersionString raw -o - "$app/Contents/Info.plist")" = "$V" ] || die "The archive is of another version. Remove $W and run this again."; case " $(lipo -archs "$app/Contents/MacOS/Starkindler") " in *" arm64 "*) ;; *) die "The app does not run on Apple silicon.";; esac
    say "Signed, and notarized by Apple. Making the disk image..."; image "$app" "$T/new.dmg"; mkdir -p dist; mv "$T/new.dmg" "$DMG"
  fi
  cp -f "$DMG" dist/Starkindler.dmg # the same file under a name that does not change, for a link to the newest
  say "Putting it on GitHub..."; awk -v v="## $V" '$0 == v { on = 1; next } /^## / { on = 0 } on' CHANGELOG.md | sed '/./,$!d' > "$T/notes.md"; git push -q origin --tags || true
  if gh release view "v$V" -R $REPO > /dev/null 2>&1; then gh release upload "v$V" -R $REPO "$DMG" dist/Starkindler.dmg --clobber; else gh release create "v$V" -R $REPO --target "$COMMIT" --title "Starkindler $V" --notes-file "$T/notes.md" "$DMG" dist/Starkindler.dmg; fi
fi

# ---- Homebrew: the cask has to have the fingerprint of the very file that people get
say "Updating the Homebrew cask..."; curl -fsSL -o "$T/published.dmg" "$URL" || die "GitHub does not hand out the disk image yet. Run this again in a minute."; SUM=$(shasum -a 256 "$T/published.dmg" | cut -d' ' -f1)
gh repo clone emkey1/homebrew-tap "$T/tap" -- -q; CASK=$T/tap/Casks/starkindler.rb; [ -f "$CASK" ] || cp mac/starkindler.rb "$CASK"; sed -i '' -E "s/^  version \".*\"/  version \"$V\"/; s/^  sha256 \".*\"/  sha256 \"$SUM\"/" "$CASK"
grep -q "Casks/starkindler.rb" "$T/tap/README.md" 2> /dev/null || sed -i '' -E 's#^(\| \[foray\].*)$#\1\
| [starkindler](Casks/starkindler.rb) | [Starkindler](https://github.com/emkey1/starkindler), a voxel exploration and strategy game: land on strange worlds, build outposts and relight a dying galaxy |#' "$T/tap/README.md"
if [ -z "$(git -C "$T/tap" status --porcelain)" ]; then say "It is already at $V."; else
  if command -v brew > /dev/null && ! brew style "$CASK" > "$T/style.log" 2>&1; then cat "$T/style.log" >&2; die "Homebrew does not like the cask, so it was not pushed."; fi
  git -C "$T/tap" add -A; git -C "$T/tap" commit -qm "Starkindler $V"; git -C "$T/tap" push -q
fi
git fetch -q --tags origin || true
say "" "Starkindler $V is out."; say "  Download   https://github.com/$REPO/releases/latest" "  Homebrew   brew install --cask emkey1/tap/starkindler" "  Browser    https://emkey1.github.io/starkindler/"
for mine in "$HOME/Applications/Starkindler.app" /Applications/Starkindler.app; do [ ! -d "$mine" ] || codesign --verify "-R=identifier \"$ID\" and anchor apple generic" "$mine" 2> /dev/null || say "" "$mine is a test build. For the released one, open $DMG and drag it there."; done
