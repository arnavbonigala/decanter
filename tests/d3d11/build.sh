#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
vc=../../deps/vkd3d-1.19/vkd3d-compiler
out=${1:-build}
mkdir -p "$out"
: > "$out/shaders.h"
for e in vs_color:vs_5_0 ps_color:ps_5_0 vs_depth:vs_5_0 vs_full:vs_5_0 ps_tex:ps_5_0 ps_lod:ps_5_0 ps_cb:ps_5_0 vs_inst:vs_5_0 cs_tex:cs_5_0 cs_buf:cs_5_0 vs_point:vs_5_0 gs_quad:gs_5_0; do
    name=${e%%:*}
    "$vc" -x hlsl -b dxbc-tpf -p "${e##*:}" -e "$name" -o "$out/$name.dxbc" shaders.hlsl
    (cd "$out" && xxd -i "$name.dxbc") >> "$out/shaders.h"
done
x86_64-w64-mingw32-gcc -O1 -std=gnu11 -ffreestanding -fno-builtin -fno-stack-check -fno-stack-protector -mno-stack-arg-probe \
    -nostdlib -nostartfiles -e start -I"$out" d3dt.c -o "$out/d3dt.exe" -lkernel32 -ld3d11
echo "$out/d3dt.exe"
