#!/bin/bash
# Cross-compile from Linux with Zig (used during development). On a Mac use ./build.sh.
set -e
cd "$(dirname "$0")"
export ZIG=${ZIG:-$(command -v zig || echo "python3 -m ziglang")} # from brew install zig, or pip install ziglang
ARCH=${ARCH:-aarch64}; D=${DEV:+-dev}; OUT=${OUT:-build/Starkindler-$ARCH$D}; O=build/obj-$ARCH$D # DEV=1 makes Starkindler Dev, which has ways to try things out, in a folder of its own
[ -d build/sdk ] || python3 mac/sdk/make_tbds.py build/sdk
FLAGS="-target $ARCH-macos.12.0 -std=c++20 -O2 -ffp-contract=off -fobjc-arc -Wno-nullability-completeness -Wno-undef-prefix -Wno-deprecated-declarations${DEV:+ -DSTARKINDLER_DEV}"
mkdir -p $O
pids=()
for f in ${SRCS:-src/*.cpp mac/*.cpp mac/*.mm}; do
  o=$O/$(basename $f).o
  if [ ! -f $o ] || [ $f -nt $o ] || [ -n "$(find src mac -name '*.h' -newer $o -print -quit)" ]; then
    echo "  cc $f"; $ZIG c++ $FLAGS -Imac/sdk/include -c $f -o $o & pids+=($!)
    if [ ${#pids[@]} -ge $(getconf _NPROCESSORS_ONLN) ]; then wait ${pids[0]}; pids=("${pids[@]:1}"); fi
  fi
done
for p in "${pids[@]}"; do wait $p; done
OBJS=""; for f in ${SRCS:-src/*.cpp mac/*.cpp mac/*.mm}; do OBJS="$OBJS $O/$(basename $f).o"; done
$ZIG c++ -target $ARCH-macos.12.0 -O2 $OBJS -o $OUT -Fbuild/sdk/Frameworks -Lbuild/sdk/lib -lobjc -framework AppKit -framework Foundation -framework CoreFoundation -framework CoreGraphics -framework Metal -framework QuartzCore -framework AudioToolbox
ls -la $OUT
