import json
import os
import sys

from capstone import x86_const as X

from y0pe import Image
from liftfn import FnLifter, CFLOW

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
LIFTED_FINAL = os.path.join(OUT, "lifted")
LIFTED = os.path.join(OUT, "lifted.tmp")
SHARD = 500


def call_targets(insns, base, text_lo, text_hi):
    own = set(i.address for i in insns)
    out = set()
    for i in insns:
        if i.mnemonic == "call" and i.operands and i.operands[0].type == X.X86_OP_IMM:
            t = i.operands[0].imm
            if text_lo <= t < text_hi:
                out.add(t - base)
        if i.mnemonic in CFLOW and i.mnemonic == "jmp" and i.operands and i.operands[0].type == X.X86_OP_IMM:
            t = i.operands[0].imm
            if text_lo <= t < text_hi and t not in own:
                out.add(t - base)
    return out


def main():
    import shutil
    if os.path.exists(LIFTED):
        shutil.rmtree(LIFTED)
    os.makedirs(LIFTED, exist_ok=True)
    img = Image()
    fl = FnLifter(img)
    funcs, n_rf, n_chunks = img.functions()
    base = img.base
    text_lo = base + img.text[1]
    text_hi = text_lo + img.text[2]
    pdata_starts = set(f["start"] for f in funcs)
    by_rva = {f["start"]: f for f in funcs}

    print(f"pdata functions: {len(pdata_starts)}")
    discovered = set()
    worklist = set()
    for f in funcs:
        try:
            insns = []
            for b, e in [(f["start"], f["end"])] + f["chunks"]:
                insns += fl.disasm_range(b, e)
        except Exception:
            continue
        for t in call_targets(insns, base, text_lo, text_hi):
            if t not in pdata_starts:
                worklist.add(t)

    synth_ok = {}
    synth_fail = set()
    passes = 0
    while worklist and passes < 12:
        passes += 1
        cur = list(worklist)
        worklist = set()
        known = pdata_starts | set(synth_ok) | set(cur)
        for rva in cur:
            if rva in synth_ok or rva in synth_fail:
                continue
            res = None
            try:
                res = fl.lift_synthetic(rva, known)
            except Exception:
                res = None
            if not res:
                synth_fail.add(rva)
                continue
            src, uns, n = res
            synth_ok[rva] = n
            try:
                insns, _ = fl.rd_decode(base + rva, text_lo, text_hi, known)
                for t in call_targets(insns, base, text_lo, text_hi):
                    if t not in pdata_starts and t not in synth_ok and t not in synth_fail:
                        worklist.add(t)
            except Exception:
                pass
    print(f"synthetic (non-pdata) functions lifted: {len(synth_ok)}, failed to decode: {len(synth_fail)}")

    emitted = sorted(pdata_starts | set(synth_ok))
    emitted_set = set(emitted)

    hdr = os.path.join(LIFTED, "funcs.h")
    with open(hdr, "w") as fh:
        fh.write('#ifndef Y0_FUNCS_H\n#define Y0_FUNCS_H\n#include "y0ctx.h"\n')
        for r in emitted:
            fh.write(f"void f_{r:x}(y0_ctx*);\n")
        fh.write("#endif\n")

    table_rows = []
    shard_idx = 0
    buf = []
    count_in_shard = 0
    total_uns_fns = 0
    total_insns = 0

    def flush():
        nonlocal shard_idx, buf, count_in_shard
        if not buf:
            return
        path = os.path.join(LIFTED, f"shard_{shard_idx:03d}.c")
        with open(path, "w") as fh:
            fh.write('#include "y0ctx.h"\n#include "y0rt.h"\n#include "funcs.h"\n')
            fh.write("\n".join(buf))
            fh.write("\n")
        shard_idx += 1
        buf = []
        count_in_shard = 0

    lift_errors = 0
    for r in emitted:
        try:
            if r in by_rva:
                src, uns, n = fl.lift_function(by_rva[r], known_starts=emitted_set)
            else:
                res = fl.lift_synthetic(r, emitted_set)
                if not res:
                    continue
                src, uns, n = res
        except Exception as ex:
            lift_errors += 1
            why = f"lifter error {type(ex).__name__}".replace('"', "'")
            src, uns, n = f'void f_{r:x}(y0_ctx* c) {{ y0_trap(c, 0x{base + r:x}ull, "{why}"); }}', True, 0
        buf.append(src)
        table_rows.append((r, n))
        total_insns += n
        if uns:
            total_uns_fns += 1
        count_in_shard += 1
        if count_in_shard >= SHARD:
            flush()
    flush()

    with open(os.path.join(LIFTED, "funcs_table.c"), "w") as fh:
        fh.write('#include "y0ctx.h"\n#include "funcs.h"\n#include <stddef.h>\n')
        fh.write("typedef struct { uint32_t rva; void (*fn)(y0_ctx*); } y0_func;\n")
        fh.write("const y0_func y0_funcs[]={\n")
        for r, n in table_rows:
            fh.write(f"{{0x{r:x}u,f_{r:x}}},\n")
        fh.write("};\n")
        fh.write(f"const size_t y0_nfuncs={len(table_rows)};\n")

    with open(os.path.join(OUT, "functions_table.csv"), "w") as fh:
        fh.write("rva,symbol,insns,source\n")
        for r, n in table_rows:
            src = "pdata" if r in pdata_starts else "calltarget"
            fh.write(f"0x{r:x},f_{r:x},{n},{src}\n")

    rep = {
        "pdata_functions": len(pdata_starts),
        "synthetic_functions": len(synth_ok),
        "synthetic_failed_decode": len(synth_fail),
        "total_emitted": len(table_rows),
        "total_instructions": total_insns,
        "functions_with_unsupported_insns": total_uns_fns,
        "shards": shard_idx,
        "functions_with_lifter_errors": lift_errors,
    }
    with open(os.path.join(LIFTED, "emit_report.json"), "w") as fh:
        json.dump(rep, fh, indent=1)
    with open(os.path.join(LIFTED, "READY"), "w") as fh:
        fh.write("compile: clang -std=gnu11 -O1 -I include -c out/lifted/*.c\n")
        fh.write("-DY0_TSO is NOT required for single-threaded bring-up; add it for\n")
        fh.write("multithreaded correctness (promotes guest loads/stores to acq/rel atomics).\n")
        fh.write("link with host/ providing y0_dispatch, y0_trap, y0_cpuid, y0_rdtsc and import impls.\n")
        fh.write("dispatch table: funcs_table.c (y0_funcs[] sorted by rva, y0_nfuncs).\n")
        fh.write(json.dumps(rep, indent=1))
    if os.path.exists(LIFTED_FINAL):
        shutil.rmtree(LIFTED_FINAL)
    os.replace(LIFTED, LIFTED_FINAL)
    print(json.dumps(rep, indent=1))


if __name__ == "__main__":
    main(*sys.argv[1:])
