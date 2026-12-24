#!/bin/bash
# Tries the Mac app's updater against a make-believe GitHub: what it offers, what it refuses, and that the app is whole afterwards
# whatever goes wrong. On Linux the system's tools are stand-ins too. On a Mac they are the real ones, with a disk image and
# signatures made here, so that also shows that the tools take the options they are given.
cd "$(dirname "$0")/.." || exit; MAC=$([ "$(uname)" = Darwin ] && echo 1); T=$(mktemp -d "${TMPDIR:-/tmp}/uptest.XXXXXX"); T=$(cd "$T" && pwd -P); trap 'rm -rf "$T"' EXIT; bad=0; mkdir -p build
if [ $MAC ]; then clang++ -std=c++20 -O1 -mmacosx-version-min=12.0 mac/update.cpp tests/update_test.cpp -o build/update_test || exit 1; else ${CXX:-g++} -std=c++20 -O1 -pthread mac/update.cpp tests/update_test.cpp -o build/update_test || exit 1; fi
ID=io.github.emkey1.Starkindler; export TOOLS=$T/tools TMPDIR=$T/tmp SAVE=$T/save APP="$T/My Apps/Starkindler.app" FILES=https://github.com/emkey1/starkindler/releases/download/ GATE=1
ok() { if eval "$2"; then echo "ok   $1"; else echo "FAIL $1"; sed 's/^/       /' "$T/said"; bad=$((bad + 1)); fi; }

tool() { mkdir -p "$(dirname "$TOOLS$1")"; { echo '#!/bin/bash'; echo "T='$T'"; cat; } > "$TOOLS$1"; chmod 755 "$TOOLS$1"; }
for t in /bin/rm /bin/sh; do echo "exec $t \"\$@\"" | tool $t; done; echo 'echo "$1" > "$T/opened"' | tool /usr/bin/open
tool /usr/bin/curl <<'X'
out=; while [ $# -gt 1 ]; do [ "$1" = -o ] && out=$2; case $1 in -sSL|-f) shift;; *) shift 2;; esac; done; url=$1
echo "$url" >> "$T/asked"; [ -f "$T/offline" ] && exit 6
if [ "$out" ]; then [ -f "$T/lost" ] && { head -c 1000 "$T/image.dmg" > "$out"; exit 18; }; : > "$out"; if [ -f "$T/slow" ]; then for i in 1 2 3 4 5 6 7 8 9 10 11 12; do head -c 500 /dev/zero >> "$out"; sleep 0.2; done; fi; cp "$T/image.dmg" "$out"; else cat "$T/api"; printf '\n%s' "$(cat "$T/code")"; fi
X
if [ $MAC ]; then
  for t in /usr/bin/hdiutil /usr/bin/codesign /usr/sbin/spctl /usr/libexec/PlistBuddy /usr/bin/ditto; do echo "[ $t = /usr/bin/ditto ] && [ -f \"\$T/full\" ] && exit 1; exec $t \"\$@\"" | tool $t; done; OURS="identifier \"$ID\""; export RULE=$OURS GATE=0
else
  tool /usr/bin/hdiutil <<'X'
if [ "$1" = attach ]; then while [ $# -gt 1 ]; do [ "$1" = -mountpoint ] && at=$2; shift; done; tar xf "$1" -C "$at" 2> /dev/null; else for at; do :; done; rm -rf "${at:?}"/*; echo gone >> "$T/detached"; fi
X
  tool /usr/bin/codesign <<'X'
for a; do case $a in "-R="*) rule=$a;; esac; done; [ "${rule#*"$(cat "$a/signature" 2> /dev/null || echo nobody)"}" != "$rule" ] && ! grep -q spoiled "$a/Contents/MacOS/Starkindler"
X
  echo 'for a; do :; done; [ -f "$a/notarized" ]' | tool /usr/sbin/spctl; echo 'sed -n "s/.*CFBundleShortVersionString<.key><string>\([^<]*\).*/\1/p" "$3"' | tool /usr/libexec/PlistBuddy
  echo '[ -f "$T/full" ] && exit 1; cp -R "$1" "$2"; [ -f "$T/spoil" ] && echo spoiled >> "$2/Contents/MacOS/Starkindler"; true' | tool /usr/bin/ditto
fi
app() { # app <where> <version> [identifier]
  rm -rf "$1"; mkdir -p "$1/Contents/MacOS"; printf '<plist version="1.0"><dict><key>CFBundleExecutable</key><string>Starkindler</string><key>CFBundleIdentifier</key><string>%s</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>%s</string></dict></plist>\n' "${3:-$ID}" "$2" > "$1/Contents/Info.plist"
  if [ $MAC ]; then cp /bin/echo "$1/Contents/MacOS/Starkindler"; codesign --force -s - --identifier "${3:-$ID}" "$1" 2> /dev/null; else echo "the game, version $2" > "$1/Contents/MacOS/Starkindler"; echo "${3:-$ID}" > "$1/signature"; touch "$1/notarized"; fi; }
image() { rm -f "$T/image.dmg"; if [ $MAC ]; then hdiutil create -quiet -fs HFS+ -volname "Starkindler" -srcfolder "$T/image" "$T/image.dmg"; else tar cf "$T/image.dmg" -C "$T/image" .; fi; }
release() { # release <tag> [name of the file] [where it is] [more JSON]
  local n=${2-Starkindler-${1#v}.dmg} more='"prerelease":false'; [ -z "${4:-}" ] || more=$4; echo 200 > "$T/code"; cat > "$T/api" <<X
{"url":"https:\/\/api.github.com\/x","author":{"login":"emkey1","tags":[],"more":{}},"tag_name":"$1","draft":false,$more,"assets":[{"name":"starkindler-${1#v}.html","size":5,"browser_download_url":"${FILES}$1/starkindler-${1#v}.html"},{"uploader":{"login":"emkey1"},"name":"$n","size":$(wc -c < "$T/image.dmg" | tr -d ' '),"browser_download_url":"${3-$FILES}$1/$n"}],"body":"## New\r\n- **Settlements** on every world,\n  see [the list](https://example.com)\r\n- \u0060code\u0060, \"quotes\" and caf\u00e9 \ud83d\ude80\r\n"}
X
}
scene() { rm -rf "$SAVE" "$TMPDIR" "$T"/{opened,asked,offline,lost,slow,full,spoil,detached,image}; mkdir -p "$SAVE" "$TMPDIR" "$T/image"; app "$APP" 1.5; app "$T/image/Starkindler.app" 1.6; if [ -f "$T/usual.dmg" ]; then cp "$T/usual.dmg" "$T/image.dmg"; else image; cp "$T/image.dmg" "$T/usual.dmg"; fi; release v1.6; } # making a disk image takes a Mac a while
go() { build/update_test "$@" > "$T/said" 2>&1; }; says() { grep -q -- "$1" "$T/said"; }; is() { grep -q ">$1<" "$APP/Contents/Info.plist"; }; clean() { [ -z "$(ls -A "$TMPDIR")" ] && [ "$(ls -A "$T/My Apps")" = Starkindler.app ]; }; later() { for _ in $(seq 100); do eval "$1" && return; sleep 0.1; done; false; }

REAL=$(sed -n 's/.*rule = "\(.*\)"; .*/\1/p' mac/update.h | sed 's/\\"/"/g'); [ $MAC ] && { csreq "-r=$REAL" -t > "$T/said" 2>&1; ok "the rule for who may sign an update is one that macOS understands" 'says "certificate leaf.subject.OU" && says "$ID"'; }
scene; go look; ok "a newer version is offered" 'says "^newer" && says "version 1.6 offer 1 auto 1" && is 1.5 && clean'; ok "with its notes in plain words" 'says "^- Settlements on every world, see the list" && says "^- code, \"quotes\" and café 🚀" && ! says "[*]" && ! says "\["'; ok "and the time is noted" 'grep -q "^last [1-9]" "$SAVE/updates.txt"'
scene; go look install; ok "it is fetched, checked and put in place" 'says "^fetching" && says "^checking" && says "^installing" && says "^done" && is 1.6'; ok "the new one opens once the old one has quit, and nothing is left over" 'later "[ -f \"$T/opened\" ]" && [ "$(cat "$T/opened")" = "$APP" ] && later clean'; [ $MAC ] && ok "still signed" 'codesign --verify --strict "$APP"'
[ $MAC ] || ok "from the address in the release, and the disk image is closed" 'grep -q "^${FILES}v1.6/Starkindler-1.6.dmg$" "$T/asked" && [ -s "$T/detached" ]'
for v in v1.5 v1.4 1.5.0 v1.4.99; do scene; release $v; go look; ok "$v is not newer than 1.5" 'says "^latest" && ! says "^newer"'; done
scene; release v1.10; HAVE=1.9 go look; ok "1.10 is newer than 1.9" 'says "^newer"'; scene; release v2; HAVE=1.9.9 go look; ok "2 is newer than 1.9.9" 'says "^newer"'; scene; release v1.6 Starkindler.dmg; go look; ok "the file without a number will do too" 'says "^newer"'
scene; echo 404 > "$T/code"; echo '{"message":"Not Found"}' > "$T/api"; go look; ok "nothing released yet is no trouble" 'says "^latest"'; scene; release v1.6 "" "$FILES" '"prerelease":true'; go look; ok "a trial version is not offered" 'says "^latest"'
scene; touch "$T/offline"; go look; ok "no connection: it says so when asked" 'says "^failed: GitHub could not be reached"'; scene; touch "$T/offline"; go quiet; ok "and keeps quiet when not" 'says "^idle" && ! says "^failed" && [ -s "$T/asked" ] && [ ! -f "$SAVE/updates.txt" ]'
scene; echo 403 > "$T/code"; go look; ok "too many questions" 'says "^failed: .*in an hour"'; for j in '' '<html>' '{"tag_name":"v1.6"' '{"tag_name":"../../x","assets":[]}' '{"tag_name":"v1.6","assets":[{"name":"x"' '[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[[['; do scene; echo "$j" > "$T/api"; go look; ok "nonsense is refused: ${j:0:32}" 'says "^failed: .*no sense" && is 1.5'; done
scene; echo '{"tag_name":"v1.6","assets":[],"body":null}' > "$T/api"; go look; ok "a release without its Mac download is not offered" 'says "^failed: .*not there yet"'; for u in https://example.com/ http://github.com/emkey1/starkindler/releases/download/ https://github.com/emkey1/starkindler/releases/download/../../../../someone/; do scene; release v1.6 Starkindler-1.6.dmg "$u"; go look install; ok "nor one from $u" 'says "^failed" && ! says "^fetching" && is 1.5'; done
same() { is 1.5 && clean && [ ! -f "$T/opened" ] && says "^failed: $1"; }
scene; app "$T/image/Starkindler.app" 1.6 com.example.other; image; release v1.6; go look install; ok "somebody else's app is thrown away" 'same "The download is not what"'
scene; [ $MAC ] && { RULE=$REAL; go look install; ok "so is one that is not signed by its maker" 'same "The download is not what"'; RULE="identifier \"$ID\""; GATE=1 go look install; ok "or not passed by Apple" 'same "The download is not what"'; }; [ $MAC ] || { unset RULE; rm "$T/image/Starkindler.app/notarized"; image; release v1.6; go look install; ok "so is one not passed by Apple" 'same "The download is not what"'; }; [ $MAC ] && export RULE=$OURS
scene; echo spoiled >> "$T/image/Starkindler.app/Contents/MacOS/Starkindler"; image; release v1.6; go look install; ok "one that was tampered with" 'same "The download is not what"'
scene; app "$T/image/Starkindler.app" 1.4; image; release v1.6; go look install; ok "and an older one under a new name" 'same "The download is not what"'
scene; touch "$T/lost"; go look install; ok "a download that breaks off changes nothing" 'same "The download did not finish"'; scene; head -c 5000 /dev/urandom > "$T/image.dmg"; release v1.6; go look install; ok "nor does one that is no disk image" 'same "The download "'; scene; touch "$T/full"; go look install; ok "nor a full disk" 'same "There was no room"'
[ $MAC ] || { scene; touch "$T/spoil"; go look install; ok "nor a copy that went wrong" 'same "The new version did not copy"'; }
scene; APP=/Volumes/Starkindler/Starkindler.app go look install; ok "from the disk image it asks to be moved first" 'says "^failed: Move Starkindler to your Applications" && ! says "^fetching"'; scene; APP="/private/var/folders/x/AppTranslocation/1/d/Starkindler.app" go look install; ok "and from where macOS puts apps it does not trust yet" 'says "^failed: Move Starkindler"'; scene; APP=$T/image/tool go look install; ok "a copy that is no app stays as it is" 'says "^failed: This copy"'
[ "$(id -u)" = 0 ] || { scene; chmod 555 "$T/My Apps"; go look install; chmod 755 "$T/My Apps"; ok "a folder that may not be changed" 'same "You are not allowed"'; }
if [ ! $MAC ]; then scene; touch "$T/slow"; go look cancel; ok "a download can be called off" 'says "^fetching" && says "^part 0" && says "version 1.6" && grep -c "^newer" "$T/said" | grep -q 2 && is 1.5 && clean'; scene; touch "$T/slow"; go look quit; ok "and quitting in the middle leaves nothing behind" 'is 1.5 && clean'; fi
today() { printf 'auto %s\nlast %s\nskip %s\n' "$1" "$2" "$3" > "$SAVE/updates.txt"; }; N=$(date +%s)
scene; go quiet; ok "it looks by itself at the first start" 'says "^newer" && says "offer 1"'; scene; today 1 $((N - 3600)) -; go quiet; ok "but not twice in a day" '[ ! -f "$T/asked" ] && says "^idle"'; scene; today 1 $((N - 90000)) -; go quiet; ok "and again the day after" 'says "^newer"'; scene; today 0 0 -; go quiet; ok "never when that is turned off" '[ ! -f "$T/asked" ] && says "auto 0"'
scene; go look skip; ok "a version can be skipped" 'says "offer 0" && grep -q "^skip 1.6" "$SAVE/updates.txt"'; scene; today 1 0 1.6; go quiet; ok "then it is not brought up again" 'says "^newer" && says "offer 0"'; go look; ok "unless somebody asks" 'says "offer 1"'; scene; today 1 0 1.6; release v1.7; go quiet; ok "and the one after it is" 'says "version 1.7 offer 1"'; scene; go look auto; ok "looking by itself can be turned off, and that is kept" 'says "auto 0" && grep -q "^auto 0" "$SAVE/updates.txt"'
[ $bad = 0 ] && echo "UPDATE TEST PASSED: 0 failures" || echo "UPDATE TEST FAILED: $bad failures"; exit $((bad > 0))
