#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
step() { echo "== $*"; }
if [ "${1:-}" != "--no-lift" ]; then
    step relift
    .venv/bin/python tools/relift.py "."
fi
step semantics
clang -std=gnu11 -O2 -mcpu=apple-m1 -w -Iinclude tools/vecsem_test.c -o out/vecsem_test && out/vecsem_test
step harness
.venv/bin/python harness.py ${Y0_HARNESS_FUNCS:-60} ${Y0_HARNESS_ITERS:-100} 3 | tee /tmp/y0harness.json
grep -q '"fail_functions": \[\]' /tmp/y0harness.json || { echo "harness found failing functions"; exit 1; }
step build
rm -f out/lifted_obj/shard_*.o
(cd host && nice -n 15 make -j${Y0_JOBS:-4} game)
dsymutil out/build/y0game -o out/build/y0game.dSYM 2>/dev/null || true
step done
