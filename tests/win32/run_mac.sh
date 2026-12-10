#!/bin/bash
cd "$(dirname "$0")"
root=$(cd ../.. && pwd)
py="$root/.venv/bin/python"
build=0
[ "${1:-}" = "--build" ] && { build=1; shift; }
tests=${*:-$(cat tests.txt)}
mkdir -p mac
fail=0
for t in $tests; do
    out="$PWD/build/out_$t"
    dlls=$(grep "^$t " dlls.txt 2>/dev/null | cut -d' ' -f2-)
    dllpaths=$(for d in $dlls; do printf '%s:' "$PWD/build/$d.dll"; done)
    if [ $build = 1 ] || [ ! -x "$out/build/y0game" ]; then
        rm -rf "$out"
        Y0_DLLS="$dllpaths" Y0_EXE="$PWD/build/$t.exe" Y0_OUT="$out" nice "$py" "$root/recomp/emit.py" > "mac/$t.lift.txt" 2>&1 || { echo "$t: lift failed"; tail -3 "mac/$t.lift.txt"; fail=1; continue; }
        "$py" "$root/tools/fix_labels.py" "$out"/lifted/shard_*.c
        (cd "$root/host" && nice make -s -j3 game GAME_OUT="$out" > "$OLDPWD/mac/$t.make.txt" 2>&1) || { echo "$t: build failed"; grep error "mac/$t.make.txt" | head; fail=1; continue; }
    fi
    run="$PWD/build/run_$t"
    rm -rf "$run" && mkdir -p "$run" && cp "build/$t.exe" "$run/"
    for d in $dlls; do cp "build/$d.dll" "$run/"; done
    TZ=America/New_York Y0_EXE_NAME=$t.exe Y0_NO_DISCORD=1 "$out/build/y0game" "$run" > "mac/$t.run.txt" 2>&1 &
    p=$!
    for i in $(seq 120); do kill -0 $p 2>/dev/null || break; sleep 1; done
    kill -9 $p 2>/dev/null && echo "$t: timed out"
    cp "$run/$t.log" "mac/$t.log" 2>/dev/null || { echo "$t: no log"; tail -5 "mac/$t.run.txt"; fail=1; continue; }
    "$py" compare.py "ref/$t.log" "mac/$t.log" || fail=1
done
exit $fail
