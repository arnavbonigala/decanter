import collections
import hashlib
import json
import os
import struct
import subprocess
import sys
import random
import re

from unicorn import *
from unicorn.x86_const import *

from y0pe import Image
from liftfn import FnLifter

OUT = os.environ.get("Y0_OUT") or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "out")
INC = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "include")

IMAGE_BASE = 0x140000000
SCRATCH_VA = 0x23c5a0000
SCRATCH_SZ = 0x10000
STACK_VA = 0x240000000
STACK_SZ = 0x40000
GS_VA = 0x280000000
GS_SZ = 0x10000
SENTINEL = 0xdeadbeef00000000
FLMASK = Y0 = 0x8d5
SCRATCH_CMP = 0x4000
STATE_BYTES = 18 * 8 + 16 * 16 + 8 * 8 + 16 * 16
YMMH_OFF = 18 * 8 + 16 * 16 + 8 * 8
MM_OFF = 18 * 8 + 16 * 16
REFRUN = os.path.join(os.path.dirname(os.path.abspath(__file__)), "refrun.c")

GPR_UC = [UC_X86_REG_RAX, UC_X86_REG_RCX, UC_X86_REG_RDX, UC_X86_REG_RBX,
          UC_X86_REG_RSP, UC_X86_REG_RBP, UC_X86_REG_RSI, UC_X86_REG_RDI,
          UC_X86_REG_R8, UC_X86_REG_R9, UC_X86_REG_R10, UC_X86_REG_R11,
          UC_X86_REG_R12, UC_X86_REG_R13, UC_X86_REG_R14, UC_X86_REG_R15]
XMM_UC = [getattr(sys.modules["unicorn.x86_const"], f"UC_X86_REG_XMM{i}") for i in range(16)]


F32_EDGE = [0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x7f800000, 0xff800000, 0x7fc00000,
            0xffc00000, 0x7fa00000, 0x00000001, 0x807fffff, 0x7f7fffff, 0xff7fffff, 0x00800000,
            0x4b000000, 0xcf000000, 0x4f000000, 0x3effffff, 0x3f000000, 0x3fc00000]
F64_EDGE = [0x0, 0x8000000000000000, 0x3ff0000000000000, 0xbff0000000000000, 0x7ff0000000000000,
            0xfff0000000000000, 0x7ff8000000000000, 0xfff8000000000000, 0x7ff4000000000000, 0x1,
            0x7fefffffffffffff, 0x41e0000000000000, 0xc1e0000000000000, 0x43e0000000000000,
            0x3fe0000000000000, 0x3ff8000000000000]
SCRATCH_PTR_SPAN = 0x2000


def _ptr(rng):
    return SCRATCH_VA + (rng.randrange(SCRATCH_PTR_SPAN) & ~15)


def _f32(rng):
    k = rng.random()
    if k < 0.25:
        return rng.choice(F32_EDGE)
    if k < 0.75:
        return struct.unpack("<I", struct.pack("<f", rng.uniform(-1000.0, 1000.0)))[0]
    return rng.getrandbits(32)


def _f64(rng):
    k = rng.random()
    if k < 0.25:
        return rng.choice(F64_EDGE)
    if k < 0.75:
        return struct.unpack("<Q", struct.pack("<d", rng.uniform(-1e6, 1e6)))[0]
    return rng.getrandbits(64)


def _gpr(rng, ptr_bias):
    k = rng.random()
    if k < ptr_bias:
        return _ptr(rng)
    if k < ptr_bias + (1 - ptr_bias) * 0.5:
        return rng.choice([0, 1, 2, 3, 7, 8, 15, 16, 31, 32, 63, 64, 255, 256, 0xffffffff, 0x80000000,
                           0x7fffffff, 0xffffffffffffffff, 0x8000000000000000, rng.randrange(1024)])
    return rng.getrandbits(64)


_POOL = {}


def _slot(rng):
    k = rng.random()
    if k < 0.35:
        return _ptr(rng)
    if k < 0.6:
        return rng.randrange(64)
    if k < 0.7:
        return 0
    if k < 0.85:
        return _f32(rng) | (_f32(rng) << 32)
    return rng.getrandbits(64)


def make_input(rng):
    g = [_gpr(rng, 0.7 if i in (1, 2, 8, 9) else 0.35) for i in range(16)]
    g[4] = STACK_VA + STACK_SZ // 2
    flags = 0x202 | (rng.getrandbits(16) & FLMASK & ~0x400)
    if rng.random() < 0.05:
        flags |= 0x400
    state = struct.pack("<16Q", *g) + struct.pack("<Q", flags) + struct.pack("<Q", 0)
    xmm = b""
    for _ in range(16):
        if rng.random() < 0.3:
            xmm += struct.pack("<QQ", _f64(rng), _f64(rng))
        else:
            xmm += struct.pack("<4I", *[_f32(rng) for _ in range(4)])
    mm = struct.pack("<8Q", *[_slot(rng) if rng.random() < 0.5 else rng.getrandbits(64) for _ in range(8)])
    ymmh = b""
    for _ in range(16):
        ymmh += struct.pack("<4I", *[_f32(rng) for _ in range(4)])
    pool = _POOL.get(id(rng))
    if pool is None or pool[1] >= 64:
        pool = [[_slot(rng) for _ in range(8192)], 0]
        _POOL[id(rng)] = pool
    pool[1] += 1
    sc = struct.pack(f"<{SCRATCH_CMP // 8}Q", *rng.choices(pool[0], k=SCRATCH_CMP // 8))
    return state + xmm + mm + ymmh, bytes(sc), g, flags, xmm


HASH_LO = 0xfef000
HASH_HI = 0x1d95200


def region_hash(buf):
    return hashlib.sha256(buf).digest()[:8]


class UcRunner:
    def __init__(self, img_mem):
        self.img_mem = bytes(img_mem)
        self.pristine = region_hash(self.img_mem[HASH_LO:HASH_HI])
        self.align = (len(img_mem) + 0xfff) & ~0xfff
        self.uc = Uc(UC_ARCH_X86, UC_MODE_64)
        self.uc.mem_map(IMAGE_BASE, self.align, UC_PROT_ALL)
        self.uc.mem_map(SCRATCH_VA, SCRATCH_SZ)
        self.uc.mem_map(STACK_VA, STACK_SZ)
        self.uc.mem_map(GS_VA, GS_SZ)
        self.dirty = []
        self.uc.hook_add(UC_HOOK_MEM_WRITE, self._w)
        self.reload_image()

    def _w(self, uc, access, addr, size, value, ud):
        if IMAGE_BASE <= addr < IMAGE_BASE + self.align:
            self.dirty.append((addr, size))

    def reload_image(self):
        self.uc.mem_write(IMAGE_BASE, self.img_mem)
        self.dirty = []

    def run(self, rva, state, scratch):
        if self.dirty:
            for addr, size in self.dirty:
                off = addr - IMAGE_BASE
                self.uc.mem_write(addr, self.img_mem[off:off + size])
            self.dirty = []
        res, err = run_unicorn_uc(self.uc, rva, state, scratch)
        if res is not None:
            if any(IMAGE_BASE + HASH_LO <= a < IMAGE_BASE + HASH_HI for a, _ in self.dirty):
                h = region_hash(bytes(self.uc.mem_read(IMAGE_BASE + HASH_LO, HASH_HI - HASH_LO)))
            else:
                h = self.pristine
            res = res + (h,)
        return res, err


def run_unicorn_uc(uc, rva, state, scratch):
    uc.reg_write(UC_X86_REG_GS_BASE, GS_VA)
    uc.reg_write(UC_X86_REG_FS_BASE, GS_VA)
    uc.reg_write(UC_X86_REG_MXCSR, 0x1f80)
    uc.reg_write(UC_X86_REG_FPCW, 0x27f)
    uc.mem_write(STACK_VA, bytes(STACK_SZ))
    uc.mem_write(SCRATCH_VA, scratch + bytes(SCRATCH_SZ - len(scratch)))
    g = struct.unpack_from("<16Q", state, 0)
    flags = struct.unpack_from("<Q", state, 128)[0]
    for r, v in zip(GPR_UC, g):
        uc.reg_write(r, v)
    uc.reg_write(UC_X86_REG_RSP, STACK_VA + STACK_SZ // 2)
    uc.mem_write(STACK_VA + STACK_SZ // 2, struct.pack("<Q", SENTINEL))
    uc.reg_write(UC_X86_REG_EFLAGS, flags)
    for i, r in enumerate(XMM_UC):
        lo, hi = struct.unpack_from("<QQ", state, 144 + 16 * i)
        uc.reg_write(r, lo | (hi << 64))
    uc.reg_write(UC_X86_REG_GS_BASE, GS_VA)
    try:
        uc.emu_start(IMAGE_BASE + rva, SENTINEL, count=200000)
    except UcError as e:
        return None, str(e)
    if uc.reg_read(UC_X86_REG_RIP) != SENTINEL:
        return None, "no-return"
    og = [uc.reg_read(r) for r in GPR_UC]
    of = uc.reg_read(UC_X86_REG_EFLAGS) & FLMASK
    ox = []
    for r in XMM_UC:
        v = uc.reg_read(r)
        ox.append(struct.pack("<QQ", v & ((1 << 64) - 1), v >> 64))
    ox += [state[MM_OFF + 8 * i:MM_OFF + 8 * i + 8] for i in range(8)]
    osc = uc.mem_read(SCRATCH_VA, SCRATCH_CMP)
    return (og, of, ox, bytes(osc)), None


def parse_out(rec):
    status = rec[0]
    if status != 0:
        return status, None
    s = rec[1:]
    g = list(struct.unpack_from("<16Q", s, 0))
    fundef = struct.unpack_from("<Q", s, 136)[0]
    flags = struct.unpack_from("<Q", s, 128)[0] & FLMASK & ~fundef
    xmm = [s[144 + 16 * i:144 + 16 * i + 16] for i in range(16)] + [s[MM_OFF + 8 * i:MM_OFF + 8 * i + 8] for i in range(8)] + [s[YMMH_OFF + 16 * i:YMMH_OFF + 16 * i + 16] for i in range(16)]
    scratch = s[STATE_BYTES:STATE_BYTES + SCRATCH_CMP]
    gh = s[STATE_BYTES + SCRATCH_CMP:STATE_BYTES + SCRATCH_CMP + 8]
    return 0, (g, flags, xmm, bytes(scratch), fundef, bytes(gh))


GNAMES = ["rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"]


def _nan32(v):
    return (v & 0x7fffffff) > 0x7f800000


def _nan64(v):
    return (v & 0x7fffffffffffffff) > 0x7ff0000000000000


def _both_nan_bytes(a, b):
    if len(a) == 4:
        va = struct.unpack("<I", a)[0]
        vb = struct.unpack("<I", b)[0]
        return _nan32(va) and _nan32(vb)
    va = struct.unpack("<Q", a)[0]
    vb = struct.unpack("<Q", b)[0]
    both64 = _nan64(va) and _nan64(vb)
    both32 = all(_nan32(struct.unpack("<I", a[k:k+4])[0]) and _nan32(struct.unpack("<I", b[k:k+4])[0]) for k in (0, 4))
    return both64 or both32


def compare(uc_res, lf_res):
    hard = []
    nan = []
    ug, uf, ux, usc, uh = uc_res
    lg, lf, lx, lsc, fundef, lh = lf_res
    if uh != lh:
        hard.append(f"global memory (.data/.tls) differs: uc={uh.hex()} lf={lh.hex()}")
    uf &= ~fundef
    for i in range(16):
        if ug[i] != lg[i]:
            d = f"{GNAMES[i]} uc={ug[i]:#x} lf={lg[i]:#x}"
            if (_nan32(ug[i] & 0xffffffff) and _nan32(lg[i] & 0xffffffff)) or (_nan64(ug[i]) and _nan64(lg[i])):
                nan.append(d)
            else:
                hard.append(d)
    if uf != lf:
        hard.append(f"flags uc={uf:#x} lf={lf:#x}")
    for i in range(len(ux)):
        if ux[i] != lx[i]:
            nm = f"xmm{i}" if i < 16 else f"mm{i - 16}" if i < 24 else f"ymm{i - 24}.hi"
            d = f"{nm} uc={ux[i].hex()} lf={lx[i].hex()}"
            lanes_ok = all(ux[i][k:k+4] == lx[i][k:k+4] or _both_nan_bytes(ux[i][k:k+4], lx[i][k:k+4]) for k in range(0, len(ux[i]), 4))
            (nan if lanes_ok else hard).append(d)
    if usc != lsc:
        for off in range(0, SCRATCH_CMP, 4):
            a, b = usc[off:off + 4], lsc[off:off + 4]
            if a != b:
                d = f"scratch+{off:#x} uc={a.hex()} lf={b.hex()}"
                (nan if _both_nan_bytes(a, b) else hard).append(d)
                if len(hard) > 3:
                    break
    return hard, nan


def gen_c(funcs_src, rvas, path):
    with open(path, "w") as fh:
        fh.write('#include "y0ctx.h"\n#include "y0rt.h"\n#include "y0eh.h"\n')
        for r in rvas:
            fh.write(f"void f_{r:x}(y0_ctx*);\n")
        for src in funcs_src:
            fh.write(src + "\n")
        fh.write(f"void (*y0_table_fn[])(y0_ctx*)={{{','.join('f_%x' % r for r in rvas)}}};\n")
        fh.write(f"uint64_t y0_table_rva[]={{{','.join('0x%xULL' % r for r in rvas)}}};\n")
        fh.write(f"int y0_table_n={len(rvas)};\n")


def build_driver(img_mem, srcs, rvas, tag="gen_test"):
    img_bin = os.path.join(OUT, f"{tag}_image.bin")
    with open(img_bin, "wb") as fh:
        fh.write(bytes(img_mem))
    gen = os.path.join(OUT, f"{tag}.c")
    gen_c(srcs, rvas, gen)
    drv = os.path.join(OUT, f"{tag}_driver")
    r = subprocess.run(["clang", "-std=gnu11", "-O1", "-ffp-contract=off", "-I", INC, "-w"] + os.environ.get("Y0_CFLAGS", "").split() + [
                        os.path.join(os.path.dirname(os.path.abspath(__file__)), "driver.c"),
                        os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "host", "xsave.c"), gen, "-o", drv],
                       capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError("compile failed:\n" + r.stderr[:4000])
    return drv, img_bin


def build_refrun():
    exe = os.path.join(OUT, "refrun")
    r = subprocess.run(["clang", "-arch", "x86_64", "-O1", "-w", REFRUN, "-o", exe], capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError("refrun compile failed:\n" + r.stderr[:4000])
    return exe


def run_campaign(img_mem, entries, iters, rng, input_fn=None, tag="gen_test", extra=None):
    input_fn = input_fn or make_input
    refrun = None
    table = {e["rva"]: e["src"] for e in entries}
    for r, src in (extra or {}).items():
        table.setdefault(r, src)
    rv = sorted(table)
    drv, img_bin = build_driver(img_mem, [table[r] for r in rv], rv, tag)
    tot = collections.Counter()
    ref_reasons = collections.Counter()
    per = []
    for e in entries:
        rva = e["rva"]
        native = e.get("ref") == "native"
        runner = None if native else UcRunner(img_mem)
        states = [input_fn(rng)[:2] for _ in range(iters)]
        inpath = os.path.join(OUT, f"{tag}_in.bin")
        with open(inpath, "wb") as fh:
            fh.write(struct.pack("<IIQQQ", iters, SCRATCH_CMP, IMAGE_BASE + rva, HASH_LO, HASH_HI))
            for st, sc in states:
                fh.write(st + sc)
        outpath = os.path.join(OUT, f"{tag}_out.bin")
        subprocess.run([drv, img_bin, inpath, outpath], capture_output=True)
        rec_sz = 1 + STATE_BYTES + SCRATCH_CMP + 8
        data = open(outpath, "rb").read()
        if native:
            refrun = refrun or build_refrun()
            refpath = os.path.join(OUT, f"{tag}_ref.bin")
            subprocess.run([refrun, img_bin, inpath, refpath], capture_output=True)
            rdata = open(refpath, "rb").read()
        c = collections.Counter()
        exdiff = None
        uc_cache = []
        for it in range(iters):
            status, lf_res = parse_out(data[4 + it * rec_sz:4 + (it + 1) * rec_sz])
            if native:
                rs, rr = parse_out(rdata[4 + it * rec_sz:4 + (it + 1) * rec_sz])
                uc_res, ucerr = ((rr[0], rr[1], rr[2], rr[3], rr[5]), None) if rs == 0 else (None, f"native status {rs}")
            else:
                uc_res, ucerr = runner.run(rva, *states[it])
            if it < 20 and not native:
                uc_cache.append(uc_res)
            if status != 0 and uc_res is None:
                c["both_faulted"] += 1
            elif status != 0:
                c["hard_fail"] += 1
                exdiff = exdiff or f"lifted status={status} but reference completed"
            elif uc_res is None:
                c["ref_fault_lifted_ok"] += 1
                ref_reasons[ucerr] += 1
            else:
                hard, nan = compare(uc_res, lf_res)
                if hard:
                    c["hard_fail"] += 1
                    if exdiff is None:
                        exdiff = hard[:4]
                        with open(os.path.join(OUT, f"fail_{rva:x}.bin"), "wb") as fh:
                            fh.write(states[it][0] + states[it][1])
                elif nan:
                    c["nan_payload_only"] += 1
                else:
                    c["bit_exact"] += 1
        fresh = UcRunner(img_mem) if uc_cache else None
        for it, prev in enumerate(uc_cache):
            if fresh.run(rva, *states[it])[0] != prev:
                c["ref_nondeterministic"] += 1
        tot.update(c)
        per.append(dict(rva=hex(rva), name=e.get("name", ""), insns=e.get("insns", 0), example=exdiff, **c))
    return tot, ref_reasons, per


def closure(fl, by_rva, known, root, cap):
    out = {}
    work = [root]
    while work:
        r = work.pop()
        if r in out:
            continue
        if r not in by_rva or len(out) >= cap:
            return None
        src, uns, n = fl.lift_function(by_rva[r], known_starts=known)
        if uns or "y0_dispatch" in src or "y0_eh_enter" in src:
            return None
        out[r] = (src, n)
        work += [int(x, 16) for x in re.findall(r"\bf_([0-9a-f]+)\(c\)", src) if int(x, 16) != r]
    return out


def main(n_funcs=120, iters=2000, seed=1):
    n_funcs, iters, seed = int(n_funcs), int(iters), int(seed)
    img = Image()
    fl = FnLifter(img)
    fl.icache = False
    fl.abi_calls = bool(os.environ.get("Y0_ABI_CALLS"))
    funcs, _, _ = img.functions()
    by_rva = {f["start"]: f for f in funcs}
    known = set(by_rva)
    leaf = json.load(open(os.path.join(OUT, "leaf_liftable.json")))
    rng = random.Random(seed)
    rng.shuffle(leaf)
    only = os.environ.get("Y0_ONLY")
    if only:
        want = set(int(x, 16) for x in only.split(","))
        leaf = [e for e in leaf if e["rva"] in want]
    entries = []
    extra = {}
    closure_mode = os.environ.get("Y0_CLOSURE")
    if closure_mode:
        pool = sorted(by_rva)
        rng.shuffle(pool)
        leaf = [{"rva": r} for r in pool]
    for e in leaf:
        if len(entries) >= n_funcs:
            break
        if closure_mode:
            got = closure(fl, by_rva, known, e["rva"], 24)
            if not got or len(got) < 2:
                continue
            src, n = got[e["rva"]]
            entries.append({"rva": e["rva"], "src": src, "insns": sum(v[1] for v in got.values()), "name": f"closure of {len(got)} fns"})
            for r, (sr, _) in got.items():
                extra[r] = sr
            continue
        src, uns, n = fl.lift_function(by_rva[e["rva"]], known_starts=known)
        if uns or "y0_dispatch" in src or set(re.findall(r"\bf_([0-9a-f]+)\(c\)", src)) - {f"{e['rva']:x}"}:
            continue
        entries.append({"rva": e["rva"], "src": src, "insns": n})
    tot, reasons, per = run_campaign(img.mem, entries, iters, rng, tag=os.environ.get("Y0_TAG", "gen_test"), extra=extra)
    summary = {"functions_tested": len(entries), "iters_per_fn": iters,
               "total_tests": len(entries) * iters, **tot,
               "ref_fault_reasons": dict(reasons.most_common(8)),
               "fail_functions": [p["rva"] for p in per if p.get("hard_fail")][:50]}
    with open(os.path.join(OUT, "harness_results.json"), "w") as fh:
        json.dump({"summary": summary, "per_function": per}, fh, indent=1)
    print(json.dumps(summary, indent=1))
    for pf in per:
        if pf.get("hard_fail"):
            print("FAIL", pf["rva"], pf["example"])


if __name__ == "__main__":
    main(*sys.argv[1:])
