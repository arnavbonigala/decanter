#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host}"
o="-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i $Y0_WIN_KEY}"
tests=${*:-u32 n32 m32 c32 c32m x32 e32 s32}
ssh $o "$Y0_WIN_SSH" 'cmd /c "if exist %TEMP%\w32m rmdir /s /q %TEMP%\w32m & mkdir %TEMP%\w32m"'
for t in $tests; do printf 'cd /d %%~dp0\r\n%s.exe\r\n' $t > build/run_$t.cmd; done
scp -q $o build/*.exe build/*.dll build/run_*.cmd "$Y0_WIN_SSH:AppData/Local/Temp/w32m/"
for t in $tests; do
    ssh $o "$Y0_WIN_SSH" "schtasks /Create /TN y0$t /TR %TEMP%\\w32m\\run_$t.cmd /SC ONCE /ST 23:59 /IT /F >nul && schtasks /Run /TN y0$t >nul"
    for i in $(seq 60); do
        sleep 1
        ssh $o "$Y0_WIN_SSH" "schtasks /Query /TN y0$t | findstr Running" >/dev/null || break
    done
    ssh $o "$Y0_WIN_SSH" "taskkill /IM $t.exe /F" >/dev/null 2>&1 || true
    ssh $o "$Y0_WIN_SSH" "schtasks /Delete /TN y0$t /F" >/dev/null
    scp -q $o "$Y0_WIN_SSH:AppData/Local/Temp/w32m/$t.log" ref/$t.log
    echo "$t: $(wc -l < ref/$t.log) lines"
done
