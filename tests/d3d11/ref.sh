#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./build.sh
ssh_opts=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
scp -q "${ssh_opts[@]}" build/d3dt.exe "$Y0_WIN_SSH:AppData/Local/Temp/d3dt/"
ssh "${ssh_opts[@]}" "$Y0_WIN_SSH" 'cmd /c "cd /d %TEMP%\d3dt && del /q *.bin d3dt.log 2>nul & d3dt.exe & type d3dt.log"' | tr -d '\r' | tail -3
rm -rf ref && mkdir ref
scp -q "${ssh_opts[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/d3dt/*.bin" ref/
echo "$(ls ref | wc -l | tr -d ' ') reference outputs"
