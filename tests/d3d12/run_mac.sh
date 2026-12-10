#!/bin/bash
cd "$(dirname "$0")"
root=$(cd ../.. && pwd)
if [ "${1:-}" = "--build" ]; then
    rm -rf build/out
    Y0_EXE="$PWD/build/d12t.exe" Y0_OUT="$PWD/build/out" "$root/.venv/bin/python" "$root/recomp/emit.py" > /dev/null || exit 1
    "$root/.venv/bin/python" "$root/tools/fix_labels.py" build/out/lifted/shard_*.c
    (cd "$root/host" && make -s game GAME_OUT="$OLDPWD/build/out" 2>&1 | grep -E "error" ; exit "${PIPESTATUS[0]}") || exit 1
fi
rm -rf mac && mkdir mac
rm -f build/*.bin build/d12t.log
Y0_HEADLESS=1 Y0_EXE_NAME=d12t.exe Y0_NO_DISCORD=1 ./build/out/build/y0game "$PWD/build" > mac/run.log 2>&1 &
p=$!
for i in $(seq 60); do kill -0 $p 2>/dev/null || break; sleep 1; done
kill -9 $p 2>/dev/null
mv build/*.bin build/d12t.log mac/ 2>/dev/null
grep -E "fatal|error|unimplemented" mac/run.log | sort | uniq -c | head
"$root/.venv/bin/python" ../d3d11/compare.py ref mac
