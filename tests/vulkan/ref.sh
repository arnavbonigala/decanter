#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host with a Vulkan driver}"
./build.sh
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
ssh "${o[@]}" "$Y0_WIN_SSH" 'cmd /c "if not exist C:\y0test\vulkan mkdir C:\y0test\vulkan"'
scp -q "${o[@]}" build/vkt.exe "$Y0_WIN_SSH:C:/y0test/vulkan/"
ssh "${o[@]}" "$Y0_WIN_SSH" 'cmd /c "cd /d C:\y0test\vulkan && del /q *.bin vkt.log 2>nul & vkt.exe & type vkt.log"' | tr -d '\r' | tail -3
rm -rf ref && mkdir ref
scp -q "${o[@]}" "$Y0_WIN_SSH:C:/y0test/vulkan/*.bin" ref/
echo "$(ls ref | wc -l | tr -d ' ') reference outputs"
