#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host with an OpenGL driver}"
d=${Y0_WIN_DIR:-C:\\y0test\\gl}
./build.sh
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"if not exist $d mkdir $d\""
scp -q "${o[@]}" build/glt.exe "$Y0_WIN_SSH:${d//\\//}/"
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"cd /d $d && del /q *.bin glt.log 2>nul & glt.exe & type glt.log\"" | tr -d '\r' | tail -4
rm -rf ref && mkdir ref
scp -q "${o[@]}" "$Y0_WIN_SSH:${d//\\//}/*.bin" ref/
echo "$(ls ref | wc -l | tr -d ' ') reference outputs"
