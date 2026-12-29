#!/bin/sh
# Builds the two modules with clang and wasm-ld. Run it in the folder of the mod.
set -e
B="clang -DK1 --target=wasm32 -mcpu=mvp -mmutable-globals -Os -ffreestanding -fno-builtin -nostdlib -Wall -Wl,--no-entry -Wl,-z,stack-size=32768 -Wl,--export=__stack_pointer -Wl,--max-memory=16777216 -Wl,--strip-all"
$B -Wl,--export-memory -o rules.wasm src/rules.c
$B -Wl,--export-memory -o view.wasm src/view.c
