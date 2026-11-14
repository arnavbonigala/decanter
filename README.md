# y0recomp

Groundwork for a static recompiler that turns the x86-64 Windows build of
Yakuza 0 into native ARM64 code, built around provable 1:1 correctness via
differential verification against a reference x86-64 executor (Unicorn).

This repo contains only tooling. No game bytes, disassembly, or lifted game
code is committed; everything derived from the binary is written to `out/`
(gitignored).

## Layout
- `y0pe.py` - PE loader, section/import/export/TLS parsing, .pdata function table, unwind-info walk.
- `analyze.py` - full static analysis, writes `out/analysis.json` (see REPORT.md).
- `lift.py` - x86-64 -> C instruction lifter (register-file + flat memory model).
- `liftfn.py` - function-level lifter: control flow, calls, .pdata and recursive-descent (non-pdata) functions.
- `coverage.py` - how much of the binary the lifter handles; writes `out/coverage.json`.
- `driver.c` - native ARM64 test driver: maps the image, runs a lifted function per forked child.
- `harness.py` - differential harness: random inputs -> Unicorn vs lifted, compares all state.
- `emit.py` - emits the full lifted corpus as sharded C + dispatch table for the host runtime.
- `include/y0ctx.h`, `include/y0rt.h` - the guest CPU-state ABI and lifter runtime helpers.

## Build / run
```
python3 -m venv .venv && .venv/bin/pip install capstone pefile unicorn
.venv/bin/python analyze.py
.venv/bin/python coverage.py
.venv/bin/python harness.py <n_funcs> <iters> <seed>
.venv/bin/python emit.py
```

## ABI
Lifted functions are `void f_<rva_hex>(y0_ctx* c)`, Windows x64 calling
convention on the guest state, identity memory mapping (guest pointer == host
pointer), image mapped at its preferred base 0x140000000. Indirect
calls/jumps and imports route through `y0_dispatch(c, va)`. See `include/`.
