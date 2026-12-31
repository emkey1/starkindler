#!/bin/bash
# One release of both versions from one commit, so that the Mac app and the browser version stay in step. It checks that the
# version number agrees everywhere, builds both, puts both through the same tests, compares the ground they grow, uses the page
# the way a person would, and leaves the app and the page in build/release. Anything that fails stops the release. The page goes
# online by itself with every push to main. The signed Mac app for everybody comes from scripts/publish.sh, on the maker's Mac.
#   ./release.sh          everything        ./release.sh quick     without the long tests
unset DEV # what only Starkindler Dev has stays out of a release
cd "$(dirname "$0")"; O=build/release; rm -rf $O; mkdir -p $O/logs; MAC=$([ "$(uname)" = Darwin ] && echo 1)
check() { local n=$1 t=$SECONDS; shift; if "$@" > "$O/logs/$n.log" 2>&1; then printf 'ok      %-18s %4d s\n' "$n" $((SECONDS - t)); else printf 'FAILED  %-18s %4d s   see %s\n' "$n" $((SECONDS - t)) "$O/logs/$n.log"; grep -m3 "^FAIL\|error:" "$O/logs/$n.log" | sed 's/^/        /'; touch $O/logs/failed; fi; }
stop() { [ ! -e $O/logs/failed ] || { echo "Not released."; exit 1; }; }

V=$(sed -n 's/.*GAME_VERSION "\(.*\)".*/\1/p' src/version.h); P=$(tr -d '\n' < mac/Info.plist | sed 's/.*CFBundleShortVersionString<[/]key>[^<]*<string>\([^<]*\).*/\1/'); C=$(sed -n 's/^## //p' CHANGELOG.md | head -1)
[ "$V" = "$P" -a "$V" = "$C" ] || { echo "The version is $V in src/version.h, $P in mac/Info.plist and $C in CHANGELOG.md. Make them agree first."; exit 1; }
COMMIT=$(git rev-parse --short HEAD); [ -z "$(git status --porcelain)" ] || { COMMIT="$COMMIT, with changes that are not committed"; [ "$1" = quick ] || { echo "Commit your changes first, so that both versions come from the same source."; exit 1; }; }
echo "Starkindler $V, from $COMMIT"

if [ $MAC ]; then check build-mac ./build.sh; else check build-mac ./build_cross.sh; check build-headless ./build_test.sh; check metal-shaders ./tests/msl_check.sh; fi
check build-browser ./build_web.sh tests; check updater ./tests/update_test.sh; check publishing ./tests/publish_test.sh; check xcode-project python3 tools/make_xcodeproj.py --check; stop

if [ "$1" != quick ]; then
  if [ ! $MAC ]; then # the Mac version's code, played by the bots; two at a time, and the one that measures speed by itself
    native() { mkdir -p $O/save-$1; SAVEDIR=$O/save-$1 ./build/lin/sk $2 $1; }
    for t in "spawn 9000" "sea 777" "stars 777" "captains 777" "ships 777" "hits 777" "carry 777" "journeys 777" "updates 777" "cards 777" "outpost 777" "trade 777" "towns 777" "life 777" "fits 777" "old 777" "bases 777" "dock 777" "leave 777" "run 777" "extras 777" "creative 777" "kits 777" "gadgets 777" "wiregame 777" "finds 777" "effects 777" "controls 777" "reels 777" "log 777" "trips 777" "market 777" "research 777" "factory 777" "reach 777" "end 777" "intro 777" "ui 1" "looks 777"; do set -- $t; check "mac-$1" native $1 $2 & while [ $(jobs -rp | wc -l) -ge 2 ]; do sleep 0.2; done; done; wait
    check mac-crew native crew 777; check same-worlds ./tests/same_worlds.sh
  fi
  check browser-tests node tests/web_tests.mjs
  if python3 -c "import playwright" 2> /dev/null; then SAVE=$([ -f $O/save-carry/world.sav ] && echo $O/save-carry/world.sav); export SAVE; [ "$SAVE" ] || unset SAVE; check browser-page python3 tests/web_page.py; check browser-count python3 tests/web_count.py; else echo "skipped browser-page: it needs playwright (pip install playwright) and Chrome"; fi
  stop
fi

if [ ! $MAC ]; then A=build/Starkindler.app; rm -rf $A; mkdir -p $A/Contents/MacOS $A/Contents/Resources; cp build/Starkindler-aarch64 $A/Contents/MacOS/Starkindler; chmod 755 $A/Contents/MacOS/Starkindler; cp mac/Info.plist $A/Contents/; cp assets/Starkindler.icns $A/Contents/Resources/; fi
(cd build && python3 - "$V" <<'PY'
import os, sys, zipfile
with zipfile.ZipFile(f"release/Starkindler-{sys.argv[1]}-mac.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for d, _, fs in sorted(os.walk("Starkindler.app")):
        for f in sorted(fs): z.write(os.path.join(d, f)) # keeps the permission to run
PY
); cp build/web/starkindler.html $O/starkindler-$V.html
echo; echo "Released in $O:"; (cd $O; ls -l *.zip *.html | awk '{print "  " $NF, $5 " bytes"}')
