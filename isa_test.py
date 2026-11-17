import collections
import json
import os
import random
import struct
import subprocess
import sys
import tempfile

from y0pe import Image
from liftfn import FnLifter
import harness

OUT = harness.OUT
SLOT = 256
KNOWN_REF_DIVERGENCE = {"popfq": "Unicorn emulates at CPL0 so POPF may change IOPL; user mode (CPL3) cannot; lifter implements CPL3 semantics",
                        "cmpxchg dword ptr": "on success Unicorn/QEMU writes EAX (zero-extending RAX); Intel SDM pseudocode writes the accumulator only on failure; lifter follows the SDM; unverified on silicon"}
KNOWN_REF_BUGS = {"lock neg": "Unicorn 2.1.4 computes different flags for LOCK NEG than for NEG on the same value; LOCK does not change flag semantics on hardware"}

SZ_REGS = {8: ("rax", "rsi", "rdi", "r10", "r11"), 4: ("eax", "esi", "edi", "r10d", "r11d"),
           2: ("ax", "si", "di", "r10w", "r11w"), 1: ("al", "sil", "dil", "r10b", "r11b")}
PTR = {8: "qword", 4: "dword", 2: "word", 1: "byte"}


def snippets(target_va):
    s = []
    for op in ("add", "sub", "adc", "sbb", "and", "or", "xor", "cmp", "test"):
        for sz, (a, b, c_, d, e) in SZ_REGS.items():
            s.append(f"{op} {a}, {b}")
            s.append(f"{op} {d}, {e}")
            s.append(f"{op} {PTR[sz]} ptr [rcx+8], {b}")
            if op != "test":
                s.append(f"{op} {b}, {PTR[sz]} ptr [rcx+16]")
            s.append(f"{op} {a}, {0x7f if sz == 1 else 0x1234 if sz == 2 else -5}")
        s.append(f"{op} ah, bl")
    for op in ("inc", "dec", "neg", "not"):
        for sz, (a, b, *_r) in SZ_REGS.items():
            s.append(f"{op} {a}")
            s.append(f"{op} {PTR[sz]} ptr [rcx+24]")
    for op in ("shl", "shr", "sar", "rol", "ror"):
        for sz, (a, *_r) in SZ_REGS.items():
            for cnt in ("1", "3", "cl", "9" if sz <= 2 else "31", "17" if sz == 1 else "0"):
                s.append(f"{op} {a}, {cnt}")
            s.append(f"{op} {PTR[sz]} ptr [rcx+32], cl")
    for sz, (a, b, *_r) in SZ_REGS.items():
        s.append(f"mul {b}")
        s.append(f"imul {b}")
        s.append(f"mul {PTR[sz]} ptr [rcx+40]")
        if sz > 1:
            s.append(f"imul {a}, {b}")
            s.append(f"imul {a}, {b}, 77")
            s.append(f"imul {a}, {b}, -3")
            s.append(f"imul {a}, {PTR[sz]} ptr [rcx+48]")
            s.append(f"div {b}")
            s.append(f"idiv {b}")
            s.append(f"xor edx, edx\ndiv {b}")
            s.append(f"{'cqo' if sz == 8 else 'cdq' if sz == 4 else 'cwd'}\nidiv {b}")
    for op in ("bt", "bts", "btr", "btc"):
        for sz in (2, 4, 8):
            a, b = SZ_REGS[sz][0], SZ_REGS[sz][1]
            s.append(f"{op} {a}, {b}")
            s.append(f"{op} {a}, 13")
            s.append(f"{op} {PTR[sz]} ptr [rcx+56], 5")
    for op in ("rcl", "rcr"):
        for sz, (a, *_r) in SZ_REGS.items():
            for cnt in ("1", "3", "cl", "8", "9", "16", "17", "31", "0"):
                s.append(f"{op} {a}, {cnt}")
            s.append(f"{op} {PTR[sz]} ptr [rcx+32], cl")
    s += ["div sil", "idiv sil", "div byte ptr [rcx+9]", "idiv byte ptr [rcx+9]",
          "movzx eax, ax\nand eax, 0x3fff\nor esi, 0x41\ndiv sil", "movsx eax, al\nor esi, 3\nidiv sil",
          "push rbp\nmov rbp, rsp\nenter 0x40, 0\nmov rax, rsp\nleave\npop rbp"]
    for op in ("bt", "bts", "btr", "btc"):
        for sz, r in ((2, "si"), (4, "esi"), (8, "rsi")):
            pre = f"and esi, 0x3ff\nsub {r}, 0x200\n"
            s.append(pre + f"{op} {PTR[sz]} ptr [rcx+0x100], {r}")
            if op != "bt":
                s.append(pre + f"lock {op} {PTR[sz]} ptr [rcx+0x100], {r}")
    for op in ("bsf", "bsr", "popcnt", "tzcnt", "lzcnt"):
        for sz in (2, 4, 8):
            s.append(f"{op} {SZ_REGS[sz][0]}, {SZ_REGS[sz][1]}")
    for src, dst in (("sil", "eax"), ("si", "eax"), ("sil", "rax"), ("si", "rax")):
        s.append(f"movzx {dst}, {src}")
        s.append(f"movsx {dst}, {src}")
    s += ["movsxd rax, esi", "movzx eax, byte ptr [rcx+3]", "movsx rax, word ptr [rcx+6]",
          "cdq", "cqo", "cwde", "cdqe", "cbw", "cwd", "bswap eax", "bswap rsi",
          "xchg rax, rsi", "xchg eax, esi", "xchg qword ptr [rcx+8], rdi", "xchg al, ah",
          "lea rax, [rsi+rdi*4+0x40]", "lea eax, [rsi+rdi*8-7]", "lea rax, [rip+0x100]",
          "mov ah, sil", "mov al, ah", "mov bh, ch", "mov word ptr [rcx], si", "mov rax, 0x123456789abcdef0",
          "cld\nmov ecx, 13\nmov rsi, rdx\nmov rdi, r8\nrep movsb",
          "cld\nmov ecx, 7\nmov rsi, rdx\nmov rdi, r8\nrep movsq",
          "cld\nmov ecx, 9\nmov rdi, r8\nrep stosd",
          "cld\nmov ecx, 33\nmov rdi, r8\nrep stosb",
          "std\nmov ecx, 5\nlea rsi, [rdx+64]\nlea rdi, [r8+64]\nrep movsd\ncld",
          "cld\nmov rsi, rdx\nlodsq", "cld\nmov rdi, r8\nstosw",
          "mov ecx, 5\nxor eax, eax\n1:\ninc eax\nloop 1b",
          "mov ecx, esi\nand ecx, 3\njrcxz 1f\nmov eax, 1\n1:",
          "stc", "clc", "cmc"]
    for cc in ("o", "no", "b", "ae", "e", "ne", "be", "a", "s", "ns", "p", "np", "l", "ge", "le", "g"):
        s.append(f"set{cc} al")
        s.append(f"set{cc} byte ptr [rcx+5]")
        s.append(f"cmov{cc} eax, esi")
        s.append(f"cmov{cc} rax, qword ptr [rcx+8]")
        s.append(f"cmp esi, edi\nj{cc} 1f\nmov eax, 1\n1:")
    for op in ("addss", "subss", "mulss", "divss", "minss", "maxss", "sqrtss"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm2, dword ptr [rcx+16]")
    for op in ("addsd", "subsd", "mulsd", "divsd", "minsd", "maxsd", "sqrtsd"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm2, qword ptr [rcx+16]")
    for op in ("addps", "subps", "mulps", "divps", "minps", "maxps", "sqrtps", "rcpps", "rsqrtps",
               "addpd", "subpd", "mulpd", "divpd", "minpd", "maxpd",
               "andps", "andnps", "orps", "xorps", "andpd", "xorpd", "pand", "pandn", "por", "pxor",
               "unpcklps", "unpckhps", "unpcklpd", "unpckhpd", "punpcklbw", "punpckhbw", "punpcklwd",
               "punpckhwd", "punpckldq", "punpckhdq", "punpcklqdq", "punpckhqdq",
               "paddb", "paddw", "paddd", "paddq", "psubb", "psubw", "psubd", "psubq",
               "pcmpeqb", "pcmpeqw", "pcmpeqd", "pcmpeqq", "pcmpgtb", "pcmpgtw", "pcmpgtd", "pcmpgtq",
               "cvtdq2ps", "cvttps2dq", "cvtps2dq", "cvtpd2ps", "cvttpd2dq", "cvtpd2dq"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm3, xmmword ptr [rcx+32]")
    for op in ("comiss", "ucomiss"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm2, dword ptr [rcx+16]")
    for op in ("comisd", "ucomisd"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm2, qword ptr [rcx+16]")
    s += ["cvtss2sd xmm0, xmm1", "cvtsd2ss xmm0, xmm1", "cvtsi2ss xmm0, esi", "cvtsi2ss xmm0, rsi",
          "cvtsi2sd xmm0, esi", "cvtsi2sd xmm0, rsi", "cvttss2si eax, xmm1", "cvttss2si rax, xmm1",
          "cvtss2si eax, xmm1", "cvtss2si rax, xmm1", "cvttsd2si eax, xmm1", "cvttsd2si rax, xmm1",
          "cvtsd2si eax, xmm1", "cvtsd2si rax, xmm1", "cvtps2pd xmm0, xmm1", "cvtdq2pd xmm0, xmm1",
          "cvtss2sd xmm0, dword ptr [rcx+16]", "cvttss2si eax, dword ptr [rcx+16]",
          "movmskps eax, xmm1", "pmovmskb eax, xmm1", "movddup xmm0, xmm1", "movddup xmm0, qword ptr [rcx+8]",
          "movd xmm0, esi", "movd eax, xmm1", "movq xmm0, rsi", "movq rax, xmm1", "movq xmm0, xmm1",
          "movd dword ptr [rcx], xmm2", "movq xmm3, qword ptr [rcx+8]", "movq qword ptr [rcx], xmm2",
          "movss xmm0, xmm1", "movss xmm0, dword ptr [rcx+4]", "movss dword ptr [rcx+4], xmm1",
          "movsd xmm0, xmm1", "movsd xmm0, qword ptr [rcx+8]", "movsd qword ptr [rcx+8], xmm1",
          "movaps xmm0, xmm1", "movaps xmm0, xmmword ptr [rcx+16]", "movaps xmmword ptr [rcx+16], xmm1",
          "movups xmm0, xmmword ptr [rcx+3]", "movdqu xmmword ptr [rcx+5], xmm1", "movdqa xmm4, xmm5",
          "lddqu xmm0, xmmword ptr [rcx+1]", "movlps xmm0, qword ptr [rcx+8]", "movhps xmm0, qword ptr [rcx+8]",
          "movlps qword ptr [rcx+8], xmm1", "movhps qword ptr [rcx+8], xmm1", "movnti dword ptr [rcx], esi",
          "blendvps xmm1, xmm2, xmm0", "lahf", "sahf", "pushfq\npop rax", "lock xadd dword ptr [rcx], esi",
          "lock cmpxchg qword ptr [rcx], rsi", "xadd eax, esi", "cmpxchg esi, edi",
          "lock cmpxchg16b xmmword ptr [rcx+16]", "mov rax, qword ptr [rcx+16]\nmov rdx, qword ptr [rcx+24]\nlock cmpxchg16b xmmword ptr [rcx+16]",
          "lock cmpxchg8b qword ptr [rcx+8]", "mov eax, dword ptr [rcx+8]\nmov edx, dword ptr [rcx+12]\nlock cmpxchg8b qword ptr [rcx+8]"]
    for sz in (1, 2, 4, 8):
        a, b = SZ_REGS[sz][0], SZ_REGS[sz][1]
        P = PTR[sz]
        s += [f"xadd {P} ptr [rcx+8], {b}", f"lock xadd {P} ptr [rcx+8], {b}", f"xadd {a}, {b}",
              f"cmpxchg {P} ptr [rcx+8], {b}", f"lock cmpxchg {P} ptr [rcx+8], {b}", f"cmpxchg {a}, {b}",
              f"mov {a}, {P} ptr [rcx+8]\nlock cmpxchg {P} ptr [rcx+8], {b}",
              f"lock add {P} ptr [rcx+16], {b}", f"lock inc {P} ptr [rcx+16]", f"lock dec {P} ptr [rcx+16]",
              f"lock or {P} ptr [rcx+16], {b}", f"lock and {P} ptr [rcx+16], {b}", f"lock xor {P} ptr [rcx+16], {b}",
              f"lock sub {P} ptr [rcx+16], {b}", f"lock neg {P} ptr [rcx+16]", f"xchg {P} ptr [rcx+24], {b}",
              f"lock xadd {P} ptr [rcx+3], {b}"]
    s += ["sahf\nlahf", "lahf", "pushfq\npop rax", "push rsi\npopfq\npushfq\npop rax", "xlatb",
          "cld\nmov rdi, r8\nscasb", "cld\nmov rdi, r8\nscasd", "cld\nmov rsi, rdx\nmov rdi, r8\ncmpsb",
          "cld\nmov rsi, rdx\nmov rdi, r8\ncmpsq",
          "cld\nmov ecx, 40\nmov rdi, r8\nmov eax, 0\nrepne scasb",
          "cld\nmov ecx, 40\nmov rdi, r8\nmov al, byte ptr [r8+5]\nrepne scasb",
          "cld\nmov ecx, 12\nmov rsi, rdx\nmov rdi, rdx\nrepe cmpsb",
          "cld\nmov ecx, 12\nmov rsi, rdx\nmov rdi, r8\nrepe cmpsd",
          "cmpsd xmm0, xmm1, 1", "cmpsd xmm0, xmm1, 6", "movhlps xmm0, xmm1", "movlhps xmm0, xmm1"]
    for op in ("paddsb", "paddsw", "paddusb", "paddusw", "psubsb", "psubsw", "psubusb", "psubusw",
               "pavgb", "pavgw", "pminub", "pmaxub", "pminsw", "pmaxsw", "pminsd", "pmaxsd", "pminud",
               "pmaxud", "pminsb", "pmaxsb", "pminuw", "pmaxuw", "pmullw", "pmulhw", "pmulhuw", "pmulld",
               "pmuludq", "pmaddwd", "pabsb", "pabsw", "pabsd", "packsswb", "packuswb", "packssdw",
               "packusdw", "pshufb", "pmovzxbw", "pmovzxbd", "pmovzxbq", "pmovzxwd", "pmovzxwq",
               "pmovzxdq", "pmovsxbw", "pmovsxbd", "pmovsxwd", "pmovsxdq"):
        s.append(f"{op} xmm0, xmm1")
    s += ["pmovzxbd xmm0, dword ptr [rcx+4]", "pmovsxwd xmm0, qword ptr [rcx+8]", "pmaddwd xmm3, xmmword ptr [rcx+32]"]
    for imm in (1, 4, 8, 15, 16, 20, 31, 32):
        s.append(f"palignr xmm0, xmm1, {imm}")
    for imm in (0x00, 0x1b, 0x4e, 0xe4, 0x93, 0xff):
        s.append(f"shufps xmm0, xmm1, {imm}")
        s.append(f"pshufd xmm0, xmm1, {imm}")
        s.append(f"pshuflw xmm0, xmm1, {imm}")
        s.append(f"pshufhw xmm0, xmm1, {imm}")
    for imm in (0, 1, 5, 9, 15):
        s.append(f"blendps xmm0, xmm1, {imm}")
    for imm in (1, 4, 8, 15, 16):
        s.append(f"pslldq xmm0, {imm}")
        s.append(f"psrldq xmm0, {imm}")
    for op in ("pslld", "psrld", "psrad", "psllw", "psrlw", "psraw", "psllq", "psrlq"):
        for imm in (0, 1, 7, 15, 31, 33, 63):
            s.append(f"{op} xmm0, {imm}")
        s.append(f"{op} xmm0, xmm1")
    for imm in (0x10, 0x4c, 0xe3, 0x0f, 0x30, 0xc0):
        s.append(f"insertps xmm0, xmm1, {imm}")
    s.append("insertps xmm0, dword ptr [rcx+4], 0x20")
    for imm in range(4):
        s.append(f"extractps eax, xmm1, {imm}")
        s.append(f"pinsrd xmm0, esi, {imm}")
        s.append(f"pextrd eax, xmm1, {imm}")
        s.append(f"roundps xmm0, xmm1, {imm}")
        s.append(f"roundss xmm0, xmm1, {imm}")
    s += ["pinsrw xmm0, esi, 5", "pextrw eax, xmm1, 6", "pinsrb xmm0, esi, 9", "pextrb eax, xmm1, 11",
          "pinsrq xmm0, rsi, 1", "pextrq rax, xmm1, 1", "roundps xmm0, xmm1, 4"]
    for pred in range(8):
        for op in ("cmpps", "cmpss", "cmppd"):
            s.append(f"{op} xmm0, xmm1, {pred}")
    s += [f"movabs rax, {target_va}\nmov qword ptr [rcx], rax\njmp qword ptr [rcx]",
          f"movabs rax, {target_va}\nmov qword ptr [rcx+8], rax\ncall qword ptr [rcx+8]",
          f"movabs rax, {target_va}\nmov qword ptr [rcx+16], rax\nmov rdx, rcx\njmp qword ptr [rdx+16]",
          f"movabs rax, {target_va}\njmp rax",
          f"movabs rax, {target_va}\ncall rax\nadd rax, rsi"]
    return s


def native_snippets():
    s = ["paddw xmm0, xmm1", "addps xmm3, xmmword ptr [rcx+32]", "ucomiss xmm0, xmm1", "pmaddwd xmm0, xmm1"]
    return s


def assemble(text):
    with tempfile.TemporaryDirectory() as d:
        src = os.path.join(d, "t.s")
        obj = os.path.join(d, "t.o")
        open(src, "w").write(".intel_syntax noprefix\n.text\n" + text + "\nret\n")
        r = subprocess.run(["clang", "-target", "x86_64-apple-macos11", "-c", src, "-o", obj],
                           capture_output=True, text=True)
        if r.returncode:
            return None
        data = open(obj, "rb").read()
    ncmds = struct.unpack_from("<I", data, 16)[0]
    off = 32
    for _ in range(ncmds):
        cmd, sz = struct.unpack_from("<II", data, off)
        if cmd == 0x19:
            for k in range(struct.unpack_from("<I", data, off + 64)[0]):
                so = off + 72 + 80 * k
                if data[so:so + 16].rstrip(b"\0") == b"__text":
                    size = struct.unpack_from("<Q", data, so + 40)[0]
                    fo = struct.unpack_from("<I", data, so + 48)[0]
                    return data[fo:fo + size]
        off += sz
    return None


def main(iters=400, seed=5):
    iters, seed = int(iters), int(seed)
    img = Image()
    base_rva = (len(img.mem) + 0xffff) & ~0xffff
    target_rva = base_rva
    target_code = assemble("lea rax, [rax+rsi*2+1]\nxor r11d, r11d")
    texts = [] if os.environ.get("Y0_ISA_SYNTH_ONLY") else snippets(img.base + target_rva)
    native = [] if os.environ.get("Y0_ISA_SYNTH_ONLY") else native_snippets()
    blobs = [("<target>", target_code, False)]
    bad_asm = []
    only = os.environ.get("Y0_ISA_ONLY")
    if only:
        keys = only.split("|")
        texts = [t for t in texts if any(k in t for k in keys)]
        native = [t for t in native if any(k in t for k in keys)]
    for t, nat in [(t, False) for t in texts] + [(t, True) for t in native]:
        b = assemble(t)
        if b is None or len(b) > SLOT:
            bad_asm.append(t)
        else:
            blobs.append((t, b, nat))
    mem = bytearray(img.mem) + bytearray(base_rva - len(img.mem) + SLOT * len(blobs))
    for k, (t, b, _n) in enumerate(blobs):
        o = base_rva + k * SLOT
        mem[o:o + len(b)] = b
    img.mem = mem
    fl = FnLifter(img)
    known = {base_rva + k * SLOT for k in range(len(blobs))}
    entries = []
    unsupported = []
    for k, (t, b, nat) in enumerate(blobs):
        rva = base_rva + k * SLOT
        try:
            src, uns, n = fl.lift_function({"start": rva, "end": rva + len(b), "chunks": [], "unwind": {"flags": 0}},
                                           known_starts=known)
        except Exception as ex:
            unsupported.append((t, f"lifter exception {ex}"))
            continue
        if uns:
            unsupported.append((t, uns[0][2]))
            if k == 0:
                raise RuntimeError("target snippet must lift")
            continue
        entries.append({"rva": rva, "src": src, "insns": n, "name": ("[native] " if nat else "") + t.replace("\n", "; "), "ref": "native" if nat else None})
    synth = [("inc eax\nadd eax, esi\nret\n", "lea rcx, [rcx+8]\nxor eax, edi\njmp {back}"),
             ("cmp eax, 5\njb {fwd}\nsub eax, 7\nret\nnop\n", "imul eax, esi\nor eax, 8\njmp {back}"),
             ("mov dword ptr [rcx+4], eax\nret\n", "add eax, 3\ntest esi, esi\njne {back}\nadd eax, 9\njmp {back}")]
    if not os.environ.get("Y0_ISA_ONLY"):
        sbase = base_rva + SLOT * len(blobs)
        img.mem = bytearray(img.mem) + bytearray(SLOT * len(synth))
        img.text = (".text", img.text[1], sbase + SLOT * len(synth) - img.text[1], img.text[3])
        for k, (pre, body) in enumerate(synth):
            text = ".org 0\n0:\n" + pre.replace("{fwd}", "3f") + "3:\n" + body.replace("{back}", "0b")
            b = assemble(text)
            pb = assemble(".org 0\n0:\n" + pre.replace("{fwd}", "3f") + "3:\nnop")
            if b is None or pb is None:
                bad_asm.append(text)
                continue
            o = sbase + k * SLOT
            img.mem[o:o + len(b)] = b
            erva = o + len(pb) - 2
            known.add(erva)
            res = fl.lift_synthetic(erva, known)
            if not res or res[1]:
                unsupported.append((text, "synthetic lift failed"))
                continue
            entries.append({"rva": erva, "src": res[0], "insns": res[2],
                            "name": "SYNTH-ENTRY-NOT-LOWEST: " + text.replace("\n", "; ")})
    rng = random.Random(seed)
    tot, reasons, per = harness.run_campaign(bytes(img.mem), entries, iters, rng, tag="isa")
    refbug = [p for p in per if p.get("hard_fail") and any(k in p["name"] for k in list(KNOWN_REF_BUGS) + list(KNOWN_REF_DIVERGENCE))]
    fails = [p for p in per if p.get("hard_fail") and p not in refbug]
    nan_only = [p for p in per if p.get("nan_payload_only") and not p.get("hard_fail")]
    weak = [p for p in per if p.get("bit_exact", 0) < iters // 4 and not p.get("hard_fail")]
    rep = {"snippets_total": len(texts) + len(native), "assemble_failed": len(bad_asm), "lifter_unsupported": len(unsupported),
           "tested": len(entries), "iters_per_snippet": iters, **tot,
           "ref_fault_reasons": dict(reasons.most_common(6)),
           "snippets_hard_fail": len(fails), "snippets_known_reference_bug": len(refbug), "snippets_nan_only": len(nan_only),
           "snippets_low_signal": len(weak)}
    with open(os.path.join(OUT, "isa_results.json"), "w") as fh:
        json.dump({"summary": rep, "assemble_failed": bad_asm, "unsupported": unsupported,
                   "per_snippet": per}, fh, indent=1)
    print(json.dumps(rep, indent=1))
    for p in fails:
        print("FAIL", repr(p["name"]), p.get("hard_fail"), "/", iters, p["example"])
    for p in refbug:
        print("REFBUG", repr(p["name"]), p.get("hard_fail"), "/", iters)
    for p in nan_only:
        print("NAN ", repr(p["name"]), p.get("nan_payload_only"))
    for t, why in unsupported:
        print("UNSUP", repr(t), why)
    for t in bad_asm:
        print("NOASM", repr(t))


if __name__ == "__main__":
    main(*sys.argv[1:])
