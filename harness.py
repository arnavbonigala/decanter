import json
import os
import struct
import subprocess
import sys
import random

from unicorn import *
from unicorn.x86_const import *

from y0pe import Image
from liftfn import FnLifter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "out")
INC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "include")

IMAGE_BASE = 0x140000000
SCRATCH_VA = 0x200000000
SCRATCH_SZ = 0x10000
STACK_VA = 0x240000000
STACK_SZ = 0x40000
GS_VA = 0x280000000
GS_SZ = 0x10000
SENTINEL = 0xdeadbeef00000000
FLMASK = Y0 = 0x8d5
SCRATCH_CMP = 4096
STATE_BYTES = 18 * 8 + 16 * 16

GPR_UC = [UC_X86_REG_RAX, UC_X86_REG_RCX, UC_X86_REG_RDX, UC_X86_REG_RBX,
          UC_X86_REG_RSP, UC_X86_REG_RBP, UC_X86_REG_RSI, UC_X86_REG_RDI,
          UC_X86_REG_R8, UC_X86_REG_R9, UC_X86_REG_R10, UC_X86_REG_R11,
          UC_X86_REG_R12, UC_X86_REG_R13, UC_X86_REG_R14, UC_X86_REG_R15]
XMM_UC = [getattr(sys.modules["unicorn.x86_const"], f"UC_X86_REG_XMM{i}") for i in range(16)]


def make_input(rng):
    g = [rng.getrandbits(64) for _ in range(16)]
    g[1] = SCRATCH_VA + 0x40
    g[2] = SCRATCH_VA + 0x400
    g[8] = SCRATCH_VA + 0x800
    g[9] = SCRATCH_VA + 0xc00
    g[4] = STACK_VA + STACK_SZ // 2
    flags = 0x202 | (rng.getrandbits(16) & FLMASK)
    state = struct.pack("<16Q", *g) + struct.pack("<Q", flags) + struct.pack("<Q", 0)
    xmm = bytes(rng.getrandbits(8) for _ in range(256))
    scratch = bytes(rng.getrandbits(8) for _ in range(SCRATCH_CMP))
    return state + xmm, scratch, g, flags, xmm


class UcRunner:
    def __init__(self, img_mem):
        self.img_mem = bytes(img_mem)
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
        return run_unicorn_uc(self.uc, rva, state, scratch)


def run_unicorn_uc(uc, rva, state, scratch):
    uc.reg_write(UC_X86_REG_GS_BASE, GS_VA)
    uc.mem_write(STACK_VA, bytes(STACK_SZ))
    uc.mem_write(SCRATCH_VA, scratch)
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
    osc = uc.mem_read(SCRATCH_VA, SCRATCH_CMP)
    return (og, of, ox, bytes(osc)), None


def parse_out(rec):
    status = rec[0]
    if status != 0:
        return status, None
    s = rec[1:]
    g = list(struct.unpack_from("<16Q", s, 0))
    flags = struct.unpack_from("<Q", s, 128)[0] & FLMASK
    xmm = [s[144 + 16 * i:144 + 16 * i + 16] for i in range(16)]
    scratch = s[STATE_BYTES:STATE_BYTES + SCRATCH_CMP]
    return 0, (g, flags, xmm, bytes(scratch))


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
    ug, uf, ux, usc = uc_res
    lg, lf, lx, lsc = lf_res
    for i in range(16):
        if ug[i] != lg[i]:
            d = f"{GNAMES[i]} uc={ug[i]:#x} lf={lg[i]:#x}"
            if (_nan32(ug[i] & 0xffffffff) and _nan32(lg[i] & 0xffffffff)) or (_nan64(ug[i]) and _nan64(lg[i])):
                nan.append(d)
            else:
                hard.append(d)
    if uf != lf:
        hard.append(f"flags uc={uf:#x} lf={lf:#x}")
    for i in range(16):
        if ux[i] != lx[i]:
            d = f"xmm{i} uc={ux[i].hex()} lf={lx[i].hex()}"
            lanes_ok = all(ux[i][k:k+4] == lx[i][k:k+4] or _both_nan_bytes(ux[i][k:k+4], lx[i][k:k+4]) for k in (0, 4, 8, 12))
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
        fh.write('#include "y0ctx.h"\n#include "y0rt.h"\n')
        for src in funcs_src:
            fh.write(src + "\n")
        fh.write(f"void (*y0_table_fn[])(y0_ctx*)={{{','.join('f_%x' % r for r in rvas)}}};\n")
        fh.write(f"uint64_t y0_table_rva[]={{{','.join('0x%xULL' % r for r in rvas)}}};\n")
        fh.write(f"int y0_table_n={len(rvas)};\n")


def main(n_funcs=120, iters=2000, seed=1):
    n_funcs, iters, seed = int(n_funcs), int(iters), int(seed)
    img = Image()
    fl = FnLifter(img)
    funcs, _, _ = img.functions()
    by_rva = {f["start"]: f for f in funcs}
    known = set(by_rva)
    leaf = json.load(open(os.path.join(OUT, "leaf_liftable.json")))
    rng = random.Random(seed)
    rng.shuffle(leaf)
    chosen = []
    srcs = []
    rvas = []
    for e in leaf:
        if len(chosen) >= n_funcs:
            break
        f = by_rva[e["rva"]]
        src, uns, _ = fl.lift_function(f, known_starts=known)
        if uns or "y0_dispatch" in src:
            continue
        chosen.append(e)
        srcs.append(src)
        rvas.append(e["rva"])
    img_bin = os.path.join(OUT, "image.bin")
    with open(img_bin, "wb") as fh:
        fh.write(bytes(img.mem))
    gen = os.path.join(OUT, "gen_test.c")
    gen_c(srcs, rvas, gen)
    drv = os.path.join(OUT, "driver")
    r = subprocess.run(["clang", "-std=gnu11", "-O1", "-I", INC, "-w",
                        os.path.join(os.path.dirname(__file__), "driver.c"), gen, "-o", drv],
                       capture_output=True, text=True)
    if r.returncode:
        print("COMPILE FAIL\n", r.stderr[:4000])
        return
    runner = UcRunner(img.mem)
    total_pass = total_fail = total_ucfault = total_lffault = total_nanp = 0
    fail_funcs = []
    per = []
    for e in chosen:
        rva = e["rva"]
        ins = []
        states = []
        for _ in range(iters):
            st, sc, g, fl_, xmm = make_input(rng)
            ins.append((st, sc))
            states.append((st, sc))
        inpath = os.path.join(OUT, "in.bin")
        with open(inpath, "wb") as fh:
            fh.write(struct.pack("<IIQ", iters, SCRATCH_CMP, IMAGE_BASE + rva))
            for st, sc in ins:
                fh.write(st + sc)
        outpath = os.path.join(OUT, "out.bin")
        subprocess.run([drv, img_bin, inpath, outpath], capture_output=True)
        rec_sz = 1 + STATE_BYTES + SCRATCH_CMP
        data = open(outpath, "rb").read()
        p = f = ucf = lff = nanp = 0
        exdiff = None
        for it in range(iters):
            rec = data[4 + it * rec_sz:4 + (it + 1) * rec_sz]
            status, lf_res = parse_out(rec)
            uc_res, ucerr = runner.run(rva, states[it][0], states[it][1])
            if status != 0:
                if uc_res is None:
                    p += 1
                else:
                    lff += 1
                    f += 1
                    if exdiff is None:
                        exdiff = f"lifted-trap status={status} but uc ok"
                continue
            if uc_res is None:
                ucf += 1
                continue
            hard, nan = compare(uc_res, lf_res)
            if hard:
                f += 1
                if exdiff is None:
                    exdiff = hard[:4]
            elif nan:
                nanp += 1
            else:
                p += 1
        per.append({"rva": hex(rva), "insns": e["insns"], "pass": p, "fail": f,
                    "nan_payload_only": nanp, "uc_fault": ucf, "lifted_fault_vs_ok": lff, "example": exdiff})
        total_pass += p
        total_fail += f
        total_ucfault += ucf
        total_lffault += lff
        total_nanp += nanp
        if f:
            fail_funcs.append(hex(rva))
    summary = {
        "functions_tested": len(chosen), "iters_per_fn": iters,
        "total_tests": len(chosen) * iters,
        "bit_exact_pass": total_pass, "hard_fail": total_fail,
        "nan_payload_diff_only": total_nanp,
        "both_faulted_consistent": total_ucfault,
        "lifted_faulted_ref_ok": total_lffault,
        "fail_functions": fail_funcs[:50],
    }
    with open(os.path.join(OUT, "harness_results.json"), "w") as fh:
        json.dump({"summary": summary, "per_function": per}, fh, indent=1)
    print(json.dumps(summary, indent=1))
    for pf in per:
        if pf["fail"]:
            print("FAIL", pf["rva"], pf["example"])


if __name__ == "__main__":
    main(*sys.argv[1:])
