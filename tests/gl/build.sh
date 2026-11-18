#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
x86_64-w64-mingw32-gcc -O1 -fno-inline -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -nostdlib -nostartfiles -e start \
    glt.c -o build/glt.exe -lkernel32 -luser32 -lgdi32 -lopengl32
echo build/glt.exe
