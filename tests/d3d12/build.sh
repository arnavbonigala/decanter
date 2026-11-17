#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host (shaders are compiled with dxc there)}"
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
dxc='C:\Program Files (x86)\Windows Kits\10\bin\10.0.22621.0\x64\dxc.exe'
mkdir -p build
ssh "${o[@]}" "$Y0_WIN_SSH" 'cmd /c "if not exist %TEMP%\d12t mkdir %TEMP%\d12t"'
scp -q "${o[@]}" shaders.hlsl "$Y0_WIN_SSH:AppData/Local/Temp/d12t/"
: > build/compile.cmd
while IFS=: read -r name prof; do
    [ -n "$name" ] && printf '"%s" -nologo -T %s -E %s -Fo %s.cso shaders.hlsl\r\n' "$dxc" "$prof" "$name" "$name" >> build/compile.cmd
done < entries.txt
scp -q "${o[@]}" build/compile.cmd "$Y0_WIN_SSH:AppData/Local/Temp/d12t/"
ssh "${o[@]}" "$Y0_WIN_SSH" 'cmd /c "cd /d %TEMP%\d12t && del /q *.cso 2>nul & compile.cmd >nul"' | tr -d '\r'
rm -f build/*.cso
scp -q "${o[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/d12t/*.cso" build/
: > build/shaders.h
while IFS=: read -r name _; do
    [ -n "$name" ] && (cd build && xxd -i "$name.cso") >> build/shaders.h
done < entries.txt
x86_64-w64-mingw32-gcc -O1 -fno-inline -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -nostdlib -nostartfiles -e start \
    -Ibuild d12t.c -o build/d12t.exe -lkernel32 -luser32 -ld3d12 -ldxgi -ldxguid
echo build/d12t.exe
