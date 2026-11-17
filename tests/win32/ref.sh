#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host (tests are built with MSVC and run there for reference output)}"
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
tests=${*:-$(cat tests.txt)}
vc='C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
ssh "${o[@]}" "$Y0_WIN_SSH" 'cmd /c "if exist %TEMP%\w32t rmdir /s /q %TEMP%\w32t & mkdir %TEMP%\w32t"'
shopt -s nullglob
rm -rf gen && mkdir gen
for f in *.c *.cpp; do python3 order_args.py "$f" > "gen/$f"; done
cp *.h *.def gen/ 2>/dev/null || true
scp -q "${o[@]}" gen/* "$Y0_WIN_SSH:AppData/Local/Temp/w32t/"
mkdir -p build ref
for t in $tests; do
    for d in $(grep "^$t " dlls.txt 2>/dev/null | cut -d' ' -f2-); do
        def=""; [ -f $d.def ] && def="/link /DEF:$d.def"
        ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"call \"$vc\" >nul && cd /d %TEMP%\\w32t && cl /nologo /O2 /LD $d.c $def >build_$d.txt 2>&1 || type build_$d.txt\"" | tr -d '\r'
        scp -q "${o[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/w32t/$d.dll" build/
    done
    flags=$(grep "^$t " flags.txt | cut -d' ' -f2-)
    src=$t.c; std=/std:clatest; [ -f $t.cpp ] && { src=$t.cpp; std=/std:c++20; }
    ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"call \"$vc\" >nul && cd /d %TEMP%\\w32t && cl /nologo /O2 /Zi /W3 $std $flags $src /Fe$t.exe /link /DEBUG /INCREMENTAL:NO >build_$t.txt 2>&1 || type build_$t.txt\"" | tr -d '\r'
    scp -q "${o[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/w32t/$t.exe" build/
    ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"cd /d %TEMP%\\w32t && $t.exe\"" | tr -d '\r' | tail -3
    scp -q "${o[@]}" "$Y0_WIN_SSH:AppData/Local/Temp/w32t/$t.log" ref/
    echo "$t: $(wc -l < ref/$t.log | tr -d ' ') reference lines"
done
