#!/bin/bash
# Builds Starkindler.app on a Mac. Needs the Xcode command line tools (xcode-select --install).
set -e
cd "$(dirname "$0")"
APP=build/Starkindler.app; OBJ=build/obj-mac; mkdir -p "$OBJ" "$APP/Contents/MacOS" "$APP/Contents/Resources"
FLAGS="$ARCHS -std=c++20 -O2 -ffp-contract=off -fobjc-arc -mmacosx-version-min=12.0 -Wno-deprecated-declarations" # ARCHS="-arch arm64 -arch x86_64" makes an app for both kinds of Mac
ls src/*.cpp mac/*.cpp mac/*.mm | xargs -P "$(sysctl -n hw.ncpu)" -I{} sh -c "echo '  {}'; clang++ $FLAGS -c {} -o $OBJ/\$(basename {}).o"
clang++ $FLAGS $OBJ/*.o -o "$APP/Contents/MacOS/Starkindler" -framework Cocoa -framework CoreGraphics -framework Metal -framework QuartzCore -framework AudioToolbox
cp mac/Info.plist "$APP/Contents/Info.plist"; cp assets/Starkindler.icns "$APP/Contents/Resources/Starkindler.icns"
codesign --force -s - "$APP"
echo "Built $APP. Run it with: open $APP"
