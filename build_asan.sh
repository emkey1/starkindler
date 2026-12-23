#!/bin/bash
cd "$(dirname "$0")"; for f in src/*.cpp headless/*.cpp; do [ $f = src/app.cpp ] && continue; echo $f; done | xargs -P2 -I{} sh -c 'g++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Ithird -c {} -o build/asan/$(basename {}).o 2>&1 | grep error'; g++ -fsanitize=address,undefined -o build/asan/sk build/asan/*.o -l:libEGL.so.1 -lpthread
