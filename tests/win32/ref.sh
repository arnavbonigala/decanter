#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host (tests are built with MSVC and run there for reference output)}"
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
tests=${*:-$(cat tests.txt)}
vc='C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
wd=${Y0_WIN_DIR:-%TEMP%\w32t}
rd=${Y0_WIN_DIR:+/${Y0_WIN_DIR//\\//}}
rd=${rd:-AppData/Local/Temp/w32t}
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"if exist $wd rmdir /s /q $wd & mkdir $wd\""
shopt -s nullglob
rm -rf gen && mkdir gen
for f in *.c *.cpp; do python3 order_args.py "$f" > "gen/$f"; done
cp *.h *.def *.rc gen/ 2>/dev/null || true
scp -q "${o[@]}" gen/* "$Y0_WIN_SSH:$rd/"
mkdir -p build ref
for t in $tests; do
    for d in $(grep "^$t " dlls.txt 2>/dev/null | cut -d' ' -f2-); do
        def=""; [ -f $d.def ] && def="/link /DEF:$d.def"
        ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"call \"$vc\" >nul && cd /d $wd && cl /nologo /O2 /LD $d.c $def >build_$d.txt 2>&1 || type build_$d.txt\"" | tr -d '\r'
        scp -q "${o[@]}" "$Y0_WIN_SSH:$rd/$d.dll" build/
    done
    flags=$(grep "^$t " flags.txt | cut -d' ' -f2-)
    src=$t.c; std=/std:clatest; [ -f $t.cpp ] && { src=$t.cpp; std=/std:c++20; }
    res=""; [ -f $t.rc ] && res="rc /nologo $t.rc >nul && "
    ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"call \"$vc\" >nul && cd /d $wd && $res cl /nologo /O2 /Zi /W3 $std $flags $src /Fe$t.exe /link /DEBUG $([ -f $t.rc ] && echo $t.res) /INCREMENTAL:NO >build_$t.txt 2>&1 || type build_$t.txt\"" | tr -d '\r'
    scp -q "${o[@]}" "$Y0_WIN_SSH:$rd/$t.exe" build/
    ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"cd /d $wd && $t.exe\"" | tr -d '\r' | tail -3
    scp -q "${o[@]}" "$Y0_WIN_SSH:$rd/$t.log" ref/
    echo "$t: $(wc -l < ref/$t.log | tr -d ' ') reference lines"
done
