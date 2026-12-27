#!/bin/bash
# Headless Linux build used for automated play-testing.
cd "$(dirname "$0")"; mkdir -p build/lin; pids=()
for f in src/*.cpp headless/*.cpp; do o=build/lin/$(basename $f).o; if [ ! -f $o ] || [ $f -nt $o ] || [ -n "$(find headless -name "*.inc" -newer $o -print -quit)" -a $f = headless/main.cpp ] || [ -n "$(find src -name '*.h' -newer $o -print -quit)" ]; then case $f in *app.cpp) [ $f = src/app.cpp ] && continue;; esac; g++ -std=c++20 -O2 -march=native -ffp-contract=off -Ithird -c $f -o $o 2>&1 | grep -E "error" & pids+=($!); if [ ${#pids[@]} -ge $(getconf _NPROCESSORS_ONLN) ]; then wait ${pids[0]}; pids=("${pids[@]:1}"); fi; fi; done; wait
rm -f build/lin/app.cpp.o; g++ -o build/lin/sk build/lin/*.o -l:libEGL.so.1 -lpthread 2>&1 | grep -E "error|undefined" | head
