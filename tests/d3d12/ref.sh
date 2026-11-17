#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
./build.sh
rdir=${Y0_WIN_DIR:-AppData/Local/Temp/d12t}
wdir=${rdir//\//\\}
case "$rdir" in [A-Za-z]:*) ;; *) wdir="%USERPROFILE%\\$wdir" ;; esac
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
scp -q "${o[@]}" build/d12t.exe "$Y0_WIN_SSH:$rdir/"
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"cd /d $wdir && del /q *.bin d12t.log 2>nul & d12t.exe & type d12t.log\"" | tr -d '\r' | tail -3
rm -rf ref && mkdir ref
scp -q "${o[@]}" "$Y0_WIN_SSH:$rdir/*.bin" ref/
echo "$(ls ref | wc -l | tr -d ' ') reference outputs"
