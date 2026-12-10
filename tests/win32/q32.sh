#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
: "${Y0_WIN_SSH:?set Y0_WIN_SSH=user@windows-host with Steam running and logged in there}"
: "${Y0_STEAM_SDK:?set Y0_STEAM_SDK to the Steamworks SDK 1.57 public/steam header folder}"
: "${Y0_STEAM_DLL:?set Y0_STEAM_DLL to a Win64 steam_api64.dll}"
root=$(cd ../.. && pwd)
py=${Y0_PY:-$root/.venv/bin/python}
o=(-o ConnectTimeout=10 -o LogLevel=ERROR ${Y0_WIN_KEY:+-i "$Y0_WIN_KEY"})
wd=${Y0_WIN_DIR:-C:\\y0test\\steam}
rd=/${wd//\\//}
vc='C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
mkdir -p build
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"if not exist $wd\\steam mkdir $wd\\steam\""
printf 'cd /d %s\r\nq32.exe > out.txt 2>&1\r\nq32.exe manual > outm.txt 2>&1\r\necho finished > done.txt\r\n' "$wd" > build/q32run.bat
echo 480 > build/steam_appid.txt
scp -q "${o[@]}" q32.cpp steam_api64.def "$Y0_STEAM_DLL" build/q32run.bat build/steam_appid.txt "$Y0_WIN_SSH:$rd/"
scp -q "${o[@]}" "$Y0_STEAM_SDK"/*.h "$Y0_WIN_SSH:$rd/steam/"
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"call \"$vc\" >nul && cd /d $wd && lib /nologo /def:steam_api64.def /out:steam_api64.lib /machine:x64 >nul && cl /nologo /O2 /EHsc /D_CRT_SECURE_NO_WARNINGS /I. q32.cpp steam_api64.lib /Feq32.exe >b.txt || type b.txt\"" | tr -d '\r'
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"del $wd\\done.txt 2>nul & schtasks /create /f /tn y0q32 /tr $wd\\q32run.bat /sc once /st 23:59 /it >nul && schtasks /run /tn y0q32 >nul\""
until ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"if exist $wd\\done.txt (exit 0) else (exit 1)\""; do sleep 5; done
ssh "${o[@]}" "$Y0_WIN_SSH" "cmd /c \"cd /d $wd & type q32.log & echo ---- & type q32m.log\"" | tr -d '\r' > build/q32.pc.txt
scp -q "${o[@]}" "$Y0_WIN_SSH:$rd/q32.exe" build/
out="$PWD/build/out_q32"
rm -rf "$out"
Y0_EXE="$PWD/build/q32.exe" Y0_OUT="$out" nice "$py" "$root/recomp/emit.py" > build/q32.lift.txt 2>&1
"$py" "$root/tools/fix_labels.py" "$out"/lifted/shard_*.c
(cd "$root/host" && nice make -s -j4 game GAME_OUT="$out" > "$out/make.txt" 2>&1)
run="$PWD/build/run_q32"
rm -rf "$run" && mkdir -p "$run" && cp build/q32.exe "$run/"
for m in "" manual; do
    Y0_ARGS=$m Y0_STEAM_APPID=480 Y0_EXE_NAME=q32.exe Y0_NO_DISCORD=1 "$out/build/y0game" "$run" > "$run/run$m.txt" 2>&1 &
    p=$!
    for i in $(seq 60); do kill -0 $p 2>/dev/null || break; sleep 1; done
    kill -9 $p 2>/dev/null && echo "q32 $m: timed out"
done
(cat "$run/q32.log"; echo "---- "; cat "$run/q32m.log") > build/q32.mac.txt
diff -w <(sort build/q32.pc.txt) <(sort build/q32.mac.txt) && echo "q32: Mac output matches Windows"
