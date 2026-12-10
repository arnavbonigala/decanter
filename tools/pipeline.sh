#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
step() { echo "== $*"; }
[ -f "${Y0_EXE:-$HOME/Games/Yakuza0/Yakuza0.exe}" ] || { echo "set Y0_EXE to your Yakuza0.exe"; exit 1; }
tools/setup.sh
if [ ! -f out/lifted/funcs.h ]; then
    step lift
    .venv/bin/python recomp/emit.py
    .venv/bin/python tools/fix_labels.py out/lifted/shard_*.c
elif [ "${1:-}" != "--no-lift" ]; then
    step relift
    .venv/bin/python tools/relift.py "."
fi
step semantics
clang -std=gnu11 -O2 -mcpu=apple-m1 -w -Iinclude tools/vecsem_test.c -o out/vecsem_test && out/vecsem_test
step harness
[ -f out/leaf_liftable.json ] || .venv/bin/python recomp/coverage.py > /dev/null
.venv/bin/python recomp/harness.py ${Y0_HARNESS_FUNCS:-60} ${Y0_HARNESS_ITERS:-100} 3 | tee /tmp/y0harness.json
grep -q '"fail_functions": \[\]' /tmp/y0harness.json || { echo "harness found failing functions"; exit 1; }
step build
rm -f out/lifted_obj/shard_*.o
(cd host && nice -n 15 make -j${Y0_JOBS:-4} game)
dsymutil out/build/y0game -o out/build/y0game.dSYM 2>/dev/null || true
step done
