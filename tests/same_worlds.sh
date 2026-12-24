#!/bin/bash
# The same seed has to grow the same ground on the Mac and in the browser, or a journey carried from
# one to the other would find its house in a hillside. Compares a native build made with the Mac
# version's compiler against the WebAssembly build.
cd "$(dirname "$0")/.."; O=build/clang; mkdir -p $O; [ -f build/web/tests.wasm ] || ./build_web.sh tests > /dev/null
export ZIG=${ZIG:-$(command -v zig || echo "python3 -m ziglang")} # from brew install zig, or pip install ziglang
for f in src/*.cpp headless/*.cpp; do [ $f = src/app.cpp ] && continue; o=$O/$(basename $f).o; if [ ! -f $o ] || [ $f -nt $o ] || [ -n "$(find src headless \( -name '*.h' -o -name '*.inc' \) -newer $o -print -quit)" ]; then echo $f; fi; done | xargs -P2 -I{} sh -c '$ZIG c++ -target x86_64-linux-gnu -std=c++20 -O2 -mcpu=haswell -ffp-contract=off -Ithird -Wno-deprecated-enum-float-conversion -Wno-deprecated-enum-enum-conversion -c {} -o build/clang/$(basename {}).o'
$ZIG c++ -target x86_64-linux-gnu -o $O/sk $O/*.o -L/usr/lib/x86_64-linux-gnu -l:libEGL.so.1 -lpthread; bad=0
for s in ${@:-5 99 1234}; do $O/sk $s worlds | grep "^world" > /tmp/native.txt; node tests/web_tests.mjs worlds:$s -v | grep "^world" > /tmp/browser.txt; n=$(wc -l < /tmp/native.txt); d=$(diff /tmp/native.txt /tmp/browser.txt | grep -c '^<'); echo "seed $s: $n chunks, $d different"; [ $n -gt 0 -a $d = 0 ] || bad=1; done; exit $bad
