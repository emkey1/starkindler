#!/bin/bash
# Builds the browser version: the same source as the Mac app, compiled to WebAssembly with Zig
# (pip install ziglang) and packed into one page that opens anywhere, build/web/starkindler.html.
set -e
cd "$(dirname "$0")"; D=${DEV:+-dev}; O=build/obj-web$D; W=build/web$D; export W # DEV=1 makes the Dev page, in a folder of its own
mkdir -p $O $W
export ZIG=${ZIG:-$(command -v zig || echo "python3 -m ziglang")} # from brew install zig, or pip install ziglang
FLAGS="-target wasm32-wasi -std=c++20 -O3 -ffp-contract=off -msimd128 -fno-exceptions -Wno-deprecated-enum-float-conversion -Wno-deprecated-enum-enum-conversion${DEV:+ -DSTARKINDLER_DEV}"; pids=()
for f in src/*.cpp web/*.cpp; do
  [ $f = web/tests.cpp -a "$1" != tests ] && continue
  o=$O/$(basename $f).o
  if [ ! -f $o ] || [ $f -nt $o ] || [ -n "$(find src web -name '*.h' -newer $o -print -quit)" ] || [ src/gfx_gl.inc -nt $o -a $f = web/gfx_web.cpp ] || [ -n "$(find headless -name "*.inc" -newer $o -print -quit)" -a $f = web/tests.cpp ]; then
    echo "  cc $f"; $ZIG c++ $FLAGS -c $f -o $o & pids+=($!)
    if [ ${#pids[@]} -ge $(getconf _NPROCESSORS_ONLN) ]; then wait ${pids[0]}; pids=("${pids[@]:1}"); fi
  fi
done
for p in "${pids[@]}"; do wait $p; done
GAME=""; for f in src/*.cpp; do GAME="$GAME $O/$(basename $f).o"; done
$ZIG c++ -target wasm32-wasi -mexec-model=reactor -O3 -s $GAME $O/main.cpp.o $O/gfx_web.cpp.o -o $W/starkindler.wasm -Wl,--initial-memory=67108864,--max-memory=2147483648,-z,stack-size=2097152
python3 web/pack.py
if [ "$1" = tests ]; then # the same tests as the Mac version, for: node tests/web_tests.mjs
  $ZIG c++ -target wasm32-wasi -O3 $GAME $O/tests.cpp.o -o $W/tests.wasm -Wl,--initial-memory=67108864,--max-memory=2147483648,-z,stack-size=2097152
fi
