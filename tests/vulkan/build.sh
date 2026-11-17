#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
: > build/shaders.h
for s in tri.vert scale.comp tri.frag; do
    spirv-as --target-env vulkan1.1 "$s.spvasm" -o "build/$s.spv"
    spirv-val --target-env vulkan1.1 "build/$s.spv"
    (cd build && xxd -i "$s.spv") >> build/shaders.h
done
{ echo "LIBRARY vulkan-1.dll"; echo "EXPORTS"; grep -oE '(^|[^_a-zA-Z])vk[A-Z][A-Za-z0-9]*\(' vkt.c | grep -oE 'vk[A-Za-z0-9]+' | sort -u; } > build/vulkan-1.def
x86_64-w64-mingw32-dlltool -d build/vulkan-1.def -l build/libvulkan-1.a
x86_64-w64-mingw32-gcc -O1 -fno-inline -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -nostdlib -nostartfiles -e start \
    -Ibuild -idirafter /opt/homebrew/include vkt.c -o build/vkt.exe -Lbuild -lkernel32 -luser32 -lvulkan-1
echo build/vkt.exe
