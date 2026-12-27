#!/bin/sh
# needs mingw-w64 (Arch/CachyOS: sudo pacman -S mingw-w64-gcc)
set -e
cd "$(dirname "$0")"
mkdir -p build
for f in minhook/src/hook.c minhook/src/buffer.c minhook/src/trampoline.c minhook/src/hde/hde32.c; do
    i686-w64-mingw32-gcc -O2 -Iminhook/include -c "$f" -o "build/$(basename "${f%.c}").o"
done
i686-w64-mingw32-g++ -O2 -std=gnu++17 -shared -static -s -Wall -Wno-parentheses -Wno-misleading-indentation -Wno-unused-function -Iminhook/include \
    -o build/conviction_uncut.asi src/main.cpp build/*.o -ld3d9
echo "built build/conviction_uncut.asi"
