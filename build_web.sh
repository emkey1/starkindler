#!/bin/bash
# Builds the browser version: the same source as the Mac app, compiled to WebAssembly with Zig
# (pip install ziglang) and packed into one page that opens anywhere, build/web/starkindler.html.
set -e
cd "$(dirname "$0")"; O=build/obj-web; mkdir -p $O build/web
FLAGS="-target wasm32-wasi -std=c++20 -O3 -msimd128 -fno-exceptions -Wno-nullability-completeness"; pids=()
for f in src/*.cpp web/*.cpp; do
  o=$O/$(basename $f).o
  if [ ! -f $o ] || [ $f -nt $o ] || [ -n "$(find src web -name '*.h' -newer $o -print -quit)" ] || [ src/gfx_gl.inc -nt $o -a $f = web/gfx_web.cpp ]; then
    echo "  cc $f"; zig c++ $FLAGS -c $f -o $o & pids+=($!)
    if [ ${#pids[@]} -ge 2 ]; then wait ${pids[0]}; pids=("${pids[@]:1}"); fi
  fi
done
for p in "${pids[@]}"; do wait $p; done
OBJS=""; for f in src/*.cpp web/*.cpp; do OBJS="$OBJS $O/$(basename $f).o"; done
zig c++ -target wasm32-wasi -mexec-model=reactor -O3 -s $OBJS -o build/web/starkindler.wasm -Wl,--initial-memory=67108864,--max-memory=2147483648,-z,stack-size=2097152
python3 web/pack.py
ls -la build/web
