#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host (shaders are compiled with d3dcompiler_47 there)}"
ssh_opts=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
cc=(x86_64-w64-mingw32-gcc -O1 -std=gnu11 -ffreestanding -fno-builtin -fno-stack-protector -mno-stack-arg-probe -nostdlib -nostartfiles -e start)
mkdir -p build
"${cc[@]}" hlslc.c -o build/hlslc.exe -lkernel32 -ld3dcompiler_47
ssh "${ssh_opts[@]}" "$Y0_WIN_SSH" 'cmd /c "if not exist %TEMP%\d3dt mkdir %TEMP%\d3dt"'
scp -q "${ssh_opts[@]}" build/hlslc.exe shaders.hlsl entries.txt "$Y0_WIN_SSH:AppData/Local/Temp/d3dt/"
ssh "${ssh_opts[@]}" "$Y0_WIN_SSH" 'cmd /c "cd /d %TEMP%\d3dt && del /q *.dxbc 2>nul & hlslc.exe"' | tr -d '\r'
rm -f build/*.dxbc
scp -q "${ssh_opts[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/d3dt/*.dxbc" build/
: > build/shaders.h
while IFS=: read -r name _; do
    [ -n "$name" ] && (cd build && xxd -i "$name.dxbc") >> build/shaders.h
done < entries.txt
"${cc[@]}" -Ibuild d3dt.c -o build/d3dt.exe -lkernel32 -ld3d11
echo build/d3dt.exe
