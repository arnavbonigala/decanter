#!/bin/bash
cd "$(dirname "$0")"
root=$(cd ../.. && pwd)
if [ "${1:-}" = "--build" ]; then
    ./build.sh > /dev/null || exit 1
    rm -rf build/out
    Y0_EXE="$PWD/build/glt.exe" Y0_OUT="$PWD/build/out" "$root/.venv/bin/python" "$root/recomp/emit.py" > /dev/null || exit 1
    "$root/.venv/bin/python" "$root/tools/fix_labels.py" build/out/lifted/shard_*.c
    (cd "$root/host" && nice make -s -j3 game GAME_OUT="$OLDPWD/build/out" 2>&1 | grep -E "error" ; exit "${PIPESTATUS[0]}") || exit 1
fi
rm -rf mac && mkdir mac
rm -f build/*.bin build/glt.log
Y0_HEADLESS=1 Y0_EXE_NAME=glt.exe Y0_NO_DISCORD=1 ./build/out/build/y0game "$PWD/build" > mac/run.log 2>&1 &
p=$!
for i in $(seq 60); do kill -0 $p 2>/dev/null || break; sleep 1; done
kill -9 $p 2>/dev/null
mv build/*.bin build/glt.log mac/ 2>/dev/null
grep -E "fatal|error|unimplemented" mac/run.log | sort | uniq -c | head
diff ref/info.bin mac/info.bin || { echo "FAIL     info differs"; exit 1; }
"$root/.venv/bin/python" ../d3d11/compare.py ref mac
