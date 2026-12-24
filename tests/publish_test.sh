#!/bin/bash
# Runs scripts/publish.sh against stand-ins for Xcode, Apple, GitHub and Homebrew, to see that it does everything in order, stops when
# something is wrong, and goes on from where it stopped. Nothing leaves this machine, and the real tools are never called.
cd "$(dirname "$0")/.." || exit; T=$(mktemp -d); T=$(cd "$T" && pwd -P); trap 'rm -rf "$T"' EXIT; bad=0; V=$(sed -n 's/.*GAME_VERSION "\(.*\)".*/\1/p' src/version.h); export HOME=$T/home GIT_CONFIG_NOSYSTEM=1 PAUSE=0
ok() { if eval "$2"; then echo "ok   $1"; else echo "FAIL $1"; sed 's/^/       /' "$T/said"; bad=$((bad + 1)); fi; }
tool() { mkdir -p "$T/bin"; { echo '#!/bin/bash'; echo "T='$T'; V='$V'; echo \"\$(basename \"\$0\") \$*\" >> '$T/log'"; cat; } > "$T/bin/$1"; chmod 755 "$T/bin/$1"; }
echo 'echo Darwin' | tool uname; echo 'sed -n "/$2/{s/.*<string>\([^<]*\).*/\1/p;}" "${@: -1}"' | tool plutil; echo 'echo "arm64 x86_64"' | tool lipo; echo true | tool spctl; echo true | tool security; echo true | tool newfs_hfs; echo true | tool SetFile
echo 'cp -R "$1" "$2"' | tool ditto; echo 'touch "$2/.DS_Store"' | tool swift; echo '[ -f "$T/ours" ] || case " $* " in *home/Applications/Starkindler.app*) exit 1;; esac; true' | tool codesign
tool xcodebuild <<'X'
while [ $# -gt 0 ]; do case $1 in -archivePath) A=$2;; -exportPath) E=$2;; -exportArchive) what=send;; -exportNotarizedApp) what=wait;; archive) what=archive;; esac; shift; done
app() { mkdir -p "$1/Contents/MacOS"; cp mac/Info.plist "$1/Contents/"; echo game > "$1/Contents/MacOS/Starkindler"; }
case $what in archive) [ ! -f "$T/broken" ] || { echo "main.mm:1:1: error: it is broken"; exit 65; }; app "$A/Products/Applications/Starkindler.app";; send) [ -d "$A" ] && [ ! -f "$T/refused" ];; wait) n=$(cat "$T/waits"); echo $((n - 1)) > "$T/waits"; [ "$n" -le 0 ] || { echo "not yet"; exit 70; }; app "$E/Starkindler.app";; esac
X
tool diskutil <<'X'
at=/tmp/publish-test-volume; case "$1 $2 $3" in "image create blank") for f; do :; done; echo raw > "$f";; "image attach --noMount") echo "/dev/disk9 x";; "image create from") f=("$@"); echo "disk image $V $(ls -A "$T/vol" | tr '\n' ' ')" > "${f[$#-1]}";; esac
X
tool gh <<'X'
case "$1 $2" in "release view") [ -f "$T/hub/release" ] || exit 1; case "$*" in *--json*) cat "$T/hub/release";; esac;;
"release create"|"release upload") for f; do case $f in *.dmg) cp "$f" "$T/hub/"; basename "$f" >> "$T/hub/release";; *notes.md) cp "$f" "$T/hub/notes";; esac; done;;
"repo clone") git clone -q "$T/tap.git" "$4";; esac
X
echo 'while [ $# -gt 1 ]; do [ "$1" = -o ] && o=$2; shift; done; [ -f "$T/hub/$(basename "$1")" ] && cp "$T/hub/$(basename "$1")" "$o"' | tool curl; command -v shasum > /dev/null || echo 'shift 2; sha256sum "$@"' | tool shasum
if sed --version > /dev/null 2>&1; then S=$(command -v sed); { echo '#!/bin/bash'; echo 'if [ "$1" = -i ] && [ -z "$2" ]; then shift 2; set -- -i "$@"; fi'; echo "exec $S \"\$@\""; } > "$T/bin/sed"; chmod 755 "$T/bin/sed"; fi # GNU's -i takes no word after it
export PATH=$T/bin:$PATH; mkdir -p "$HOME" "$T/hub"; git config --global user.name Test; git config --global user.email test@example.com; git config --global init.defaultBranch main; git config --global protocol.file.allow always; git config --global push.negotiate false
# a copy of this repository with a GitHub of its own, and a Homebrew tap with one cask in it
mkdir "$T/repo"; git ls-files -co --exclude-standard | tar cf - -T - | tar xf - -C "$T/repo"; cd "$T/repo" || exit; sed -i.bak 's#local at="/Volumes/$vol"#local at="'"$T"'/vol"; mkdir -p "$at"; rm -rf "$at"/*#; s#if \[ -e "$at" \]; then#if false; then#' scripts/publish.sh; rm scripts/publish.sh.bak
git init -q; git add -A; git commit -qm all; git tag v1.0; git init -q --bare "$T/origin.git"; git remote add origin "$T/origin.git"; git push -q origin main; git init -q "$T/tap"; mkdir "$T/tap/Casks"; printf '| Cask | |\n|---|---|\n| [foray](Casks/foray.rb) | a file browser |\n\nMore.\n' > "$T/tap/README.md"; echo 'cask "foray" do' > "$T/tap/Casks/foray.rb"; git -C "$T/tap" add -A; git -C "$T/tap" commit -qm tap; git clone -q --bare "$T/tap" "$T/tap.git"
go() { : > "$T/log"; ./scripts/publish.sh "$@" > "$T/said" 2>&1; }; says() { grep -q -- "$1" "$T/said"; }; did() { grep -q -- "$1" "$T/log"; }; cask() { git -C "$T/tap.git" show "main:$1"; }; echo 0 > "$T/waits"

go --try; ok "--try builds, signs and makes an image to look at" 'says "It builds, for arm64 x86_64" && [ -f "dist/try/Starkindler-$V.dmg" ] && ! did "^gh" && ! did exportArchive'
echo x >> README.md; go; ok "changes that are not committed stop it" '[ $? != 0 ] && says "not committed" && ! did xcodebuild'; git checkout -q README.md; git commit -q --allow-empty -m more; go; ok "so do commits that are not on GitHub" 'says "not the main that is on GitHub" && ! did xcodebuild'; git reset -q --hard origin/main
touch "$T/broken"; go; ok "when it does not build, it says why" 'says "error: it is broken" && says "It did not build" && ! did exportArchive'; rm "$T/broken"; touch "$T/refused"; go; ok "when Apple does not take it, it stops" 'says "Apple did not take it" && ! did "release create"'; rm "$T/refused"
echo 9 > "$T/waits"; PATIENCE=3 go; ok "when Apple takes long, it can be run again" 'says "Run this again later" && ! did " archive$" && did exportArchive && [ ! -f "$T/hub/release" ]'; echo 2 > "$T/waits"; go; ok "and goes on from there, up to the end" '! did " archive$" && ! did exportArchive && says "Starkindler $V is out"'
ok "both names of the disk image are on GitHub, and are the same file" 'cmp "$T/hub/Starkindler-$V.dmg" "$T/hub/Starkindler.dmg" && grep -q "Starkindler.app" "$T/hub/Starkindler.dmg" && grep -q "Applications" "$T/hub/Starkindler.dmg"'; ok "with the notes of this version only" '[ -s "$T/hub/notes" ] && ! grep -q "^## " "$T/hub/notes" && grep -qF -e "$(awk "/^## /{n++} n==1 && /^- /" CHANGELOG.md | head -1)" "$T/hub/notes" && ! grep -qF -e "$(awk "/^## /{n++} n==2 && /^- /" CHANGELOG.md | head -1)" "$T/hub/notes"'; ok "and the old tags" 'git -C "$T/origin.git" tag | grep -qx v1.0'
sum=$(sha256sum "$T/hub/Starkindler-$V.dmg" 2> /dev/null || shasum -a 256 "$T/hub/Starkindler-$V.dmg"); ok "the cask has the version and the fingerprint" 'cask Casks/starkindler.rb | grep -q "version \"$V\"" && cask Casks/starkindler.rb | grep -q "sha256 \"${sum%% *}\"" && cask Casks/foray.rb > /dev/null'; ok "and the tap lists it, once" '[ "$(cask README.md | grep -c "Casks/starkindler.rb")" = 1 ] && cask README.md | sed -n 4p | grep -q starkindler && cask README.md | grep -q "^More"'
mkdir -p "$HOME/Applications/Starkindler.app"; go; ok "a test build on this Mac is pointed out" 'says "Applications/Starkindler.app is a test build"'; ok "running it once more changes nothing" 'says "already at $V" && ! did xcodebuild && ! did "release create" && [ "$(git -C "$T/tap.git" rev-list --count main)" = 2 ]'
[ $bad = 0 ] && echo "PUBLISH TEST PASSED: 0 failures" || echo "PUBLISH TEST FAILED: $bad failures"; exit $((bad > 0))
