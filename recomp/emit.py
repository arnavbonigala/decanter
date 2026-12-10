import json
import os
import sys

from capstone import x86_const as X

from y0pe import Image
from liftfn import FnLifter, CFLOW

OUT = os.environ.get("Y0_OUT") or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "out")
LIFTED_FINAL = os.path.join(OUT, "lifted")
LIFTED = os.path.join(OUT, "lifted.tmp")
SHARD = 500


def lea_targets(insns, base, text_lo, text_hi):
    out = set()
    for i in insns:
        if i.mnemonic == "lea" and len(i.operands) == 2 and i.operands[1].type == X.X86_OP_MEM and i.operands[1].mem.base == X.X86_REG_RIP:
            t = i.address + i.size + i.operands[1].mem.disp
            if text_lo <= t < text_hi:
                out.add(t - base)
    return out


def call_targets(insns, base, text_lo, text_hi):
    own = set(i.address for i in insns)
    out = set()
    for i in insns:
        if i.mnemonic == "call" and i.operands and i.operands[0].type == X.X86_OP_IMM:
            t = i.operands[0].imm
            if text_lo <= t < text_hi:
                out.add(t - base)
        if i.mnemonic.startswith("j") and i.operands and i.operands[0].type == X.X86_OP_IMM:
            t = i.operands[0].imm
            if text_lo <= t < text_hi and t not in own:
                out.add(t - base)
    return out


def reloc_code_targets(img, lo, hi, in_text=False):
    import struct
    out = set()
    for blk in getattr(img.pe, "DIRECTORY_ENTRY_BASERELOC", []):
        for e in blk.entries:
            if e.type == 10 and (in_text or not (lo <= e.rva < hi)):
                v = struct.unpack_from("<Q", img.mem, e.rva)[0] - img.base
                if lo <= v < hi:
                    out.add(v)
    return out


def module_images():
    exe = Image()
    total = exe.size + sum(Image(p).size for p in filter(None, os.environ.get("Y0_DLLS", "").split(os.pathsep)))
    if total > 32 << 20 and getattr(exe.pe, "DIRECTORY_ENTRY_BASERELOC", None):
        exe = Image(base=0x7000000000)
    mods = [exe]
    nxt = (exe.base + exe.size + 0xffff) & ~0xffff
    for path in filter(None, os.environ.get("Y0_DLLS", "").split(os.pathsep)):
        probe = Image(path)
        base = nxt
        nxt = (base + probe.size + 0xffff) & ~0xffff
        mods.append(Image(path, base=base, name_off=base - exe.base))
    return mods


def main():
    import shutil
    if os.path.exists(LIFTED):
        shutil.rmtree(LIFTED)
    os.makedirs(LIFTED, exist_ok=True)
    mods = module_images()
    plans = [plan_module(m) for m in mods]
    write_outputs(mods, plans)


def plan_module(img):
    fl = FnLifter(img)
    fl.abi_flags = True
    fl.abi_calls = True
    funcs, n_rf, n_chunks = img.functions()
    base = img.base
    text_lo = base + img.text[1]
    text_hi = text_lo + img.text[2]
    pdata_starts = set(f["start"] for f in funcs)
    by_rva = {f["start"]: f for f in funcs}

    print(f"pdata functions: {len(pdata_starts)}")
    discovered = set()
    worklist = set()
    lea_seen = set()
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
        lea_seen.update(lea_targets(insns, base, text_lo, text_hi))

    import bisect, struct
    ranges = sorted((b, e) for f in funcs for b, e in [(f["start"], f["end"])] + f["chunks"])
    starts_sorted = [b for b, e in ranges]

    def inside_known(rva):
        k = bisect.bisect_right(starts_sorted, rva) - 1
        return k >= 0 and ranges[k][0] <= rva < ranges[k][1]

    if getattr(img.pe, "DIRECTORY_ENTRY_BASERELOC", None):
        fl.addr_taken = {base + r for r in lea_seen | reloc_code_targets(img, text_lo - base, text_hi - base, True)}
    reloc_seeds = 0
    for rva in reloc_code_targets(img, text_lo - base, text_hi - base):
        if rva not in pdata_starts and not inside_known(rva):
            worklist.add(rva)
            reloc_seeds += 1
    print(f"code pointers from relocations seeded as functions: {reloc_seeds}")
    for rva in [img.pe.OPTIONAL_HEADER.AddressOfEntryPoint] + [e.address for e in getattr(img.pe, "DIRECTORY_ENTRY_EXPORT", type("x", (), {"symbols": []})).symbols]:
        if rva and text_lo - base <= rva < text_hi - base and rva not in pdata_starts:
            worklist.add(rva)
    rva_seeds = 0
    tlo, thi = text_lo - base, text_hi - base
    for name, va, size, ch in img.sections:
        if ch & 0x20000000:
            continue
        end = min(va + size, len(img.mem)) - 3
        for off in range(va, end, 4):
            v = struct.unpack_from("<I", img.mem, off)[0]
            if tlo <= v < thi and not v & 15 and v not in pdata_starts and v not in worklist and not inside_known(v):
                worklist.add(v)
                rva_seeds += 1
    print(f"code RVAs in data seeded as functions: {rva_seeds}")
    if not getattr(img.pe, "DIRECTORY_ENTRY_BASERELOC", None):
        abs_seeds = 0
        for name, va, size, ch in img.sections:
            if ch & 0x20000000:
                continue
            end = min(va + size, len(img.mem)) - 7
            for off in range(va, end, 8):
                v = struct.unpack_from("<Q", img.mem, off)[0] - base
                if tlo <= v < thi and v not in pdata_starts and v not in worklist and not inside_known(v):
                    worklist.add(v)
                    abs_seeds += 1
        print(f"absolute code pointers in data of an image without relocations seeded as functions: {abs_seeds}")
    lea_seeds = 0
    for rva in lea_seen:
        if rva not in pdata_starts and not inside_known(rva) and rva not in worklist:
            worklist.add(rva)
            lea_seeds += 1
    print(f"code addresses from rip-relative lea seeded as functions: {lea_seeds}")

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
                for t in call_targets(insns, base, text_lo, text_hi) | {x for x in lea_targets(insns, base, text_lo, text_hi) if not inside_known(x)}:
                    if t not in pdata_starts and t not in synth_ok and t not in synth_fail:
                        worklist.add(t)
            except Exception:
                pass
    print(f"synthetic (non-pdata) functions lifted: {len(synth_ok)}, failed to decode: {len(synth_fail)}")

    emitted = sorted(pdata_starts | set(synth_ok))
    return {"fl": fl, "img": img, "emitted": emitted, "by_rva": by_rva, "pdata": pdata_starts, "synth": synth_ok, "synth_fail": synth_fail}


_PLANS = None
_EMITTED = {}


def _lift_one(job):
    i, r = job
    p = _PLANS[i]
    fl, img, by_rva = p["fl"], p["img"], p["by_rva"]
    es = _EMITTED.get(i)
    if es is None:
        es = _EMITTED[i] = set(p["emitted"])
    try:
        if r in by_rva:
            src, uns, n = fl.lift_function(by_rva[r], known_starts=es)
        else:
            res = fl.lift_synthetic(r, es)
            if not res:
                return None
            src, uns, n = res
        return src, uns, n, 0
    except Exception as ex:
        why = f"lifter error {type(ex).__name__}".replace('"', "'")
        return f'void f_{r + img.name_off:x}(y0_ctx* c) {{ y0_trap(c, 0x{img.base + r:x}ull, "{why}"); }}', True, 0, 1


def write_outputs(mods, plans):
    import shutil
    hdr = os.path.join(LIFTED, "funcs.h")
    with open(hdr, "w") as fh:
        fh.write('#ifndef Y0_FUNCS_H\n#define Y0_FUNCS_H\n#include "y0ctx.h"\n')
        for p in plans:
            for r in p["emitted"]:
                fh.write(f"void f_{r + p['img'].name_off:x}(y0_ctx*);\n")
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
            fh.write('#include "y0ctx.h"\n#include "y0rt.h"\n#include "y0eh.h"\n#include "funcs.h"\n')
            fh.write("\n".join(buf))
            fh.write("\n")
        shard_idx += 1
        buf = []
        count_in_shard = 0

    global _PLANS
    _PLANS = plans
    jobs = [(i, r) for i, p in enumerate(plans) for r in p["emitted"]]
    import multiprocessing
    nproc = int(os.environ.get("Y0_LIFT_JOBS") or max(1, (os.cpu_count() or 2) - 2))
    lift_errors = 0
    src_of = []
    with multiprocessing.get_context("fork").Pool(nproc) as pool:
        for (i, r), out in zip(jobs, pool.imap(_lift_one, jobs, chunksize=64)):
            if out is None:
                continue
            src, uns, n, err = out
            p = plans[i]
            lift_errors += err
            buf.append(src)
            table_rows.append((r + p["img"].name_off, n))
            src_of.append("pdata" if r in p["pdata"] else "calltarget")
            total_insns += n
            if uns:
                total_uns_fns += 1
            count_in_shard += 1
            va = r + p["img"].name_off
            if count_in_shard >= 4 * SHARD or (count_in_shard >= SHARD // 4 and (((va * 0x9E3779B97F4A7C15) & (2**64 - 1)) >> 40) % SHARD == 0):
                flush()
    flush()
    with open(os.path.join(LIFTED, "modules_table.c"), "w") as fh:
        fh.write('#include <stdint.h>\n#include <stddef.h>\n')
        fh.write("typedef struct { const char* name; uint64_t base, preferred; uint32_t size; } y0_module_desc;\n")
        fh.write("const y0_module_desc y0_modules[]={\n")
        for m in mods[1:]:
            fh.write(f'{{"{os.path.basename(m.path)}",0x{m.base:x}ull,0x{m.preferred:x}ull,0x{m.size:x}u}},\n')
        fh.write("{0,0,0,0}};\n")
        fh.write(f"const size_t y0_nmodules={len(mods) - 1};\n")
        fh.write(f"const uint64_t y0_exe_base=0x{mods[0].base:x}ull;\n")
    with open(os.path.join(OUT, "modules.json"), "w") as fh:
        json.dump([{"path": m.path, "base": m.base, "name_off": m.name_off} for m in mods], fh)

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
        for (r, n), src in zip(table_rows, src_of):
            fh.write(f"0x{r:x},f_{r:x},{n},{src}\n")

    rep = {
        "modules": len(mods),
        "pdata_functions": sum(len(p["pdata"]) for p in plans),
        "synthetic_functions": sum(len(p["synth"]) for p in plans),
        "synthetic_failed_decode": sum(len(p["synth_fail"]) for p in plans),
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
