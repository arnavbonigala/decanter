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
KNOWN_REF_DIVERGENCE = {"rcpss": "RCPSS and RSQRTSS are approximations whose low bits differ between Intel, AMD and Rosetta 2; the lifter returns the exact result", "rsqrtss": "see rcpss", "popfq": "Unicorn emulates at CPL0 so POPF may change IOPL; user mode (CPL3) cannot; lifter implements CPL3 semantics",
                        "fnstenv": "Rosetta 2 stores zeros in the reserved upper halves of the FNSTENV image; Intel silicon (verified 2026-11-19) stores 0xffff there, as the lifter does",
                        "vpsrlvq": "Rosetta 2 uses only the low 32 bits of each 64-bit shift count; Intel silicon (verified 2026-11-19) and the SDM return 0 for any count above 63, as the lifter does",
                        "cmpxchg dword ptr": "on success Unicorn/QEMU writes EAX (zero-extending RAX); Intel SDM pseudocode writes the accumulator only on failure; lifter follows the SDM; unverified on silicon"}
KNOWN_REF_BUGS = {"lock neg": "Unicorn 2.1.4 computes different flags for LOCK NEG than for NEG on the same value; LOCK does not change flag semantics on hardware",
                  "vptest": "Rosetta 2 leaves SF, OF, AF and PF unchanged for VEX VPTEST; hardware clears them as for PTEST",
                  "vtestps": "Rosetta 2 leaves SF, OF, AF and PF unchanged for VTESTPS; the SDM clears them", "vtestpd": "see vtestps"}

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
    for op in ("shld", "shrd"):
        for sz in (2, 4, 8):
            a, b = SZ_REGS[sz][0], SZ_REGS[sz][1]
            for cnt in ("1", "3", "8", "15"):
                s.append(f"{op} {a}, {b}, {cnt}")
            if sz > 2:
                s += [f"{op} {a}, {b}, 31", f"{op} {a}, {b}, 0", f"{op} {a}, {b}, cl", f"{op} {PTR[sz]} ptr [rcx+8], {b}, cl"]
            s += [f"{op} {PTR[sz]} ptr [rcx+8], {b}, 5", f"and ecx, 15\n{op} {a}, {b}, cl"]
        s.append(f"{op} rax, rsi, 63")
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
    s += ["movntps xmmword ptr [rcx+16], xmm1", "movntpd xmmword ptr [rcx+16], xmm1", "movntdq xmmword ptr [rcx+16], xmm1",
          "movntdqa xmm0, xmmword ptr [rcx+16]", "mov rdi, rcx\nmaskmovdqu xmm0, xmm1", "lea rdi, [rcx+3]\nmaskmovdqu xmm2, xmm3"]
    for op in ("sqrtpd", "haddps", "hsubps", "haddpd", "hsubpd", "addsubps", "addsubpd", "movshdup", "movsldup",
               "pmaddubsw", "pmulhrsw", "psignb", "psignw", "psignd", "phaddw", "phaddd", "phsubw", "phsubd", "phaddsw",
               "phsubsw", "pmuldq", "ptest", "aesenc", "aesenclast", "aesdec", "aesdeclast", "aesimc"):
        s.append(f"{op} xmm0, xmm1")
        s.append(f"{op} xmm3, xmmword ptr [rcx+32]")
    s += ["movmskpd eax, xmm1", "movmskpd rax, xmm2", "rcpss xmm0, xmm1", "rcpss xmm0, dword ptr [rcx+4]",
          "rsqrtss xmm0, xmm1", "rsqrtss xmm0, dword ptr [rcx+4]", "pblendvb xmm1, xmm2", "pblendvb xmm3, xmmword ptr [rcx+32]",
          "mpsadbw xmm3, xmmword ptr [rcx+32], 5", "pblendw xmm3, xmmword ptr [rcx+32], 0x5a", "shufpd xmm3, xmmword ptr [rcx+32], 2",
          "pclmulqdq xmm3, xmmword ptr [rcx+32], 0x11", "aeskeygenassist xmm3, xmmword ptr [rcx+32], 0x1b"]
    for imm in range(8):
        s.append(f"mpsadbw xmm0, xmm1, {imm}")
    for imm in range(4):
        s.append(f"shufpd xmm0, xmm1, {imm}")
    for imm in (0x00, 0x01, 0x10, 0x11):
        s.append(f"pclmulqdq xmm0, xmm1, {imm}")
    for imm in (0x00, 0x01, 0x36, 0x80):
        s.append(f"aeskeygenassist xmm0, xmm1, {imm}")
    for imm in (0x00, 0x0f, 0x81, 0xff):
        s.append(f"pblendw xmm0, xmm1, {imm}")
    s += [f"movabs rax, {target_va}\nmov qword ptr [rcx], rax\njmp qword ptr [rcx]",
          f"movabs rax, {target_va}\nmov qword ptr [rcx+8], rax\ncall qword ptr [rcx+8]",
          f"movabs rax, {target_va}\nmov qword ptr [rcx+16], rax\nmov rdx, rcx\njmp qword ptr [rdx+16]",
          f"movabs rax, {target_va}\njmp rax",
          f"movabs rax, {target_va}\ncall rax\nadd rax, rsi"]
    return s


def native_snippets():
    s = ["paddw xmm0, xmm1", "addps xmm3, xmmword ptr [rcx+32]", "ucomiss xmm0, xmm1", "pmaddwd xmm0, xmm1"]
    for op in ("shld", "shrd"):
        s += [f"and ecx, 15\n{op} {r}, cl" for r in ("ax, si", "eax, esi", "rax, rsi")]
    for op in ("paddb", "paddw", "paddd", "paddq", "psubb", "psubw", "psubd", "psubq", "paddsb", "paddsw", "paddusb",
               "paddusw", "psubsb", "psubsw", "psubusb", "psubusw", "pcmpeqb", "pcmpeqw", "pcmpeqd", "pcmpgtb", "pcmpgtw",
               "pcmpgtd", "pmullw", "pmulhw", "pmulhuw", "pmuludq", "pmaddwd", "psadbw", "pavgb", "pavgw", "pminub",
               "pmaxub", "pminsw", "pmaxsw", "pand", "pandn", "por", "pxor", "punpckhbw", "punpckhwd", "punpckhdq",
               "packsswb", "packuswb", "packssdw", "psllw", "pslld", "psllq", "psrlw", "psrld", "psrlq", "psraw", "psrad",
               "pshufb"):
        s.append(f"{op} mm0, mm1")
        s.append(f"{op} mm2, mm2")
        s.append(f"{op} mm3, qword ptr [rcx+40]")
    for op in ("punpcklbw", "punpcklwd", "punpckldq"):
        s.append(f"{op} mm0, mm1")
        s.append(f"{op} mm3, dword ptr [rcx+40]")
    for op in ("psllw", "pslld", "psllq", "psrlw", "psrld", "psrlq", "psraw", "psrad"):
        for imm in (0, 1, 7, 15, 31, 33, 63):
            s.append(f"{op} mm4, {imm}")
    for imm in (0, 1, 3, 7, 8, 9, 15, 16, 40):
        s.append(f"palignr mm0, mm1, {imm}")
    for imm in (0x00, 0x1b, 0x4e, 0xe4, 0x93):
        s.append(f"pshufw mm0, mm1, {imm}")
    s.append("pshufw mm0, qword ptr [rcx+8], 0x39")
    for imm in (0, 3, 6):
        s.append(f"pinsrw mm0, esi, {imm}")
        s.append(f"pextrw eax, mm1, {imm}")
    s += ["pinsrw mm0, word ptr [rcx+6], 2", "pmovmskb eax, mm1",
          "movd mm0, esi", "movd mm0, dword ptr [rcx+4]", "movd eax, mm1", "movd dword ptr [rcx+4], mm1",
          "movq mm0, rsi", "movq mm0, qword ptr [rcx+8]", "movq rax, mm1", "movq qword ptr [rcx+8], mm1",
          "movq mm0, mm1", "movntq qword ptr [rcx+8], mm2", "movq2dq xmm0, mm1", "movdq2q mm0, xmm1",
          "mov rdi, rcx\nmaskmovq mm0, mm1", "emms", "movq mm0, mm1\nemms",
          "movq mm0, qword ptr [rcx]\npaddw mm0, qword ptr [rcx+8]\npsubusb mm0, mm5\nmovq qword ptr [rcx+16], mm0\nemms"]
    for op in ("pmaddubsw", "pmulhrsw", "psignb", "psignw", "psignd", "phaddw", "phaddd", "phsubw", "phsubd", "phaddsw",
               "phsubsw", "pabsb", "pabsw", "pabsd"):
        s.append(f"{op} mm0, mm1")
        s.append(f"{op} mm3, qword ptr [rcx+40]")
    for sz in (4, 8):
        a, b, c_, d, e = SZ_REGS[sz]
        P = PTR[sz]
        s += [f"andn {a}, {b}, {c_}", f"andn {a}, {b}, {P} ptr [rcx+8]", f"mulx {a}, {b}, {c_}", f"mulx {a}, {a}, {c_}",
              f"mulx {d}, {e}, {P} ptr [rcx+8]", f"shlx {a}, {b}, {c_}", f"shrx {a}, {b}, {c_}", f"sarx {a}, {b}, {c_}",
              f"shlx {a}, {P} ptr [rcx+8], {c_}", f"bzhi {a}, {b}, {c_}", f"bzhi {a}, {P} ptr [rcx+8], {c_}",
              f"and {c_}, 0x3f\nbzhi {a}, {b}, {c_}"]
        for imm in (0, 1, 13, 31, 63):
            s.append(f"rorx {a}, {b}, {imm & (sz * 8 - 1)}")
    s += vex_snippets()
    for rc in (0x027f, 0x067f, 0x0a7f, 0x0e7f):
        pre = f"mov word ptr [rcx], {rc}\nfldcw word ptr [rcx]\n"
        s += [pre + "fld qword ptr [rcx+8]\nfistp dword ptr [rcx+16]\nfnstcw word ptr [rcx+24]",
              pre + "fld qword ptr [rcx+8]\nfrndint\nfstp qword ptr [rcx+16]",
              pre + "fld qword ptr [rcx+8]\nfistp qword ptr [rcx+16]\nfninit\nfnstcw word ptr [rcx+24]",
              pre + "fld qword ptr [rcx+8]\nfisttp dword ptr [rcx+16]"]
    s += ["mov rax, 0x401c000000000000\nmov [rcx+8], rax\nmov rax, 0x4000000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0xc01e000000000000\nmov [rcx+8], rax\nmov rax, 0x4000000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x4024000000000000\nmov [rcx+8], rax\nmov rax, 0x4008000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x4202a05f20000000\nmov [rcx+8], rax\nmov rax, 0x4008000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x401c000000000000\nmov [rcx+8], rax\nmov rax, 0x4000000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem1\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0xc01e000000000000\nmov [rcx+8], rax\nmov rax, 0x4000000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem1\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x4024000000000000\nmov [rcx+8], rax\nmov rax, 0x4008000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem1\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x4202a05f20000000\nmov [rcx+8], rax\nmov rax, 0x4008000000000000\nmov [rcx+16], rax\nfld qword ptr [rcx+16]\nfld qword ptr [rcx+8]\nfprem1\nfnstsw ax\nand eax, 0x4700\nfstp qword ptr [rcx+24]\nfstp st(0)",
          "mov rax, 0x0000000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x8000000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x3ff0000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0xbff0000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x7ff0000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0xfff0000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x7ff8000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x0000000000000001\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)",
          "mov rax, 0x7e37e43c8800759c\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxam\nfnstsw ax\nand eax, 0x4700\nfstp st(0)"]
    s += ["fld1\nfldz\ncmp eax, esi\nfcmovb st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmove st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovbe st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovu st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovnb st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovne st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovnbe st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "fld1\nfldz\ncmp eax, esi\nfcmovnu st(0), st(1)\nfstp qword ptr [rcx+16]\nfstp st(0)",
          "mov rax, 0x4028000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]",
          "mov rax, 0xbfd8000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]",
          "mov rax, 0x7e37e43c8800759c\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]",
          "mov rax, 0x00003739a252b281\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]",
          "mov rax, 0x7ff0000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]",
          "mov rax, 0x0000000000000000\nmov [rcx+8], rax\nfld qword ptr [rcx+8]\nfxtract\nfstp qword ptr [rcx+16]\nfstp qword ptr [rcx+24]"]
    s += avx256_snippets()
    for sz in (4, 8):
        a, b, c_, d, e = SZ_REGS[sz]
        P = PTR[sz]
        s += [f"blsr {a}, {b}", f"blsi {a}, {b}", f"blsmsk {a}, {b}", f"blsr {a}, {P} ptr [rcx+8]", f"xor {b}, {b}\nblsr {a}, {b}",
              f"xor {b}, {b}\nblsi {a}, {b}", f"xor {b}, {b}\nblsmsk {a}, {b}", f"bextr {a}, {b}, {c_}", f"mov {c_}, 0x0810\nbextr {a}, {b}, {c_}",
              f"mov {c_}, 0x4003\nbextr {a}, {b}, {c_}", f"mov {c_}, 0x0050\nbextr {a}, {b}, {c_}", f"pdep {a}, {b}, {c_}", f"pext {a}, {b}, {c_}",
              f"pdep {a}, {b}, {P} ptr [rcx+8]", f"adcx {a}, {b}", f"adox {a}, {b}", f"stc\nadcx {a}, {b}", f"adox {a}, {P} ptr [rcx+8]",
              f"adox {a}, {b}\nadox {b}, {c_}", f"adcx {a}, {b}\nadcx {b}, {c_}", f"adcx {a}, {b}\nadox {b}, {c_}\nadcx {c_}, {a}\nadox {a}, {b}",
              f"movbe {a}, {P} ptr [rcx+8]", f"movbe {P} ptr [rcx+8], {b}", f"crc32 {a}, {b}" if sz == 8 else f"crc32 {a}, {b}",
              f"crc32 {a}, byte ptr [rcx+3]", f"crc32 {a}, {P} ptr [rcx+8]"]
    xs = "lea rdi, [rsp-0x800]\nand rdi, -64\nvpxor xmm0, xmm0, xmm0\nvmovdqu ymmword ptr [rdi+512], ymm0\nvmovdqu ymmword ptr [rdi+544], ymm0\n"
    s += [xs + "mov eax, 7\nxor edx, edx\nxsave [rdi]\nvpcmpeqd ymm1, ymm1, ymm1\nvxorps ymm2, ymm2, ymm2\nxrstor [rdi]",
          xs + "mov eax, 7\nxor edx, edx\nxsave64 [rdi]\nvpcmpeqd ymm1, ymm1, ymm1\nmov eax, 2\nxrstor64 [rdi]",
          xs + "mov eax, 3\nxor edx, edx\nxsave [rdi]\nvpcmpeqd ymm1, ymm1, ymm1\nmov eax, 7\nxrstor [rdi]",
          xs + "mov eax, 7\nxor edx, edx\nxsaveopt [rdi]\nvpcmpeqd ymm3, ymm3, ymm3\nxrstor [rdi]",
          xs + "fxsave [rdi]\npcmpeqd xmm4, xmm4\nxorps xmm5, xmm5\nfxrstor [rdi]",
          xs + "fxsave64 [rdi]\npcmpeqd xmm6, xmm6\nfxrstor64 [rdi]\nmovdqu xmm7, xmmword ptr [rdi+160+16*6]"]
    for imm in (0xff, 0xf1, 0x3c, 0x71, 0x0f):
        s += [f"dpps xmm0, xmm1, {imm}", f"vdpps xmm2, xmm3, xmm4, {imm}"]
    for imm in (0x33, 0x31, 0x12, 0x20):
        s += [f"dppd xmm0, xmm1, {imm}", f"dppd xmm5, xmmword ptr [rcx+16], {imm}"]
    for imm in (0x00, 0x04, 0x08, 0x0c, 0x01, 0x10, 0x30, 0x40, 0x1a, 0x3a, 0x45, 0x0d, 0x02, 0x6c):
        s += [f"pcmpistri xmm0, xmm1, {imm}", f"pcmpistrm xmm2, xmm3, {imm}", f"pcmpistri xmm4, xmmword ptr [rcx+16], {imm}",
              f"mov eax, 5\nmov edx, 9\npcmpestri xmm0, xmm1, {imm}", f"mov eax, -3\nmov edx, 20\npcmpestrm xmm5, xmm6, {imm}",
              f"mov rax, 7\nmov rdx, -2\npcmpestri xmm1, xmm2, {imm}", "pxor xmm7, xmm7\nmovss xmm7, xmm1\n" + f"pcmpistri xmm0, xmm7, {imm}"]
    s += ["lea rdi, [rsp-0x100]\nand rdi, -16\nfnstenv [rdi]\nmov eax, dword ptr [rdi]\nmov edx, dword ptr [rdi+4]\nfldenv [rdi]\nfnstcw word ptr [rdi]\nmovzx esi, word ptr [rdi]",
          "lea rdi, [rsp-0x100]\nand rdi, -16\nmov word ptr [rdi-4], 0xc7f\nfldcw word ptr [rdi-4]\nfnstenv [rdi]\nmov eax, dword ptr [rdi]\nfnstcw word ptr [rdi]\nmovzx esi, word ptr [rdi]\nmov word ptr [rdi], 0x37f\nfldenv [rdi]\nfnstcw word ptr [rdi]\nmovzx edx, word ptr [rdi]"]
    s += ["movbe ax, word ptr [rcx+2]", "movbe word ptr [rcx+2], si", "crc32 eax, si", "crc32 eax, sil", "crc32 rax, sil", "crc32 eax, word ptr [rcx+2]"]
    return s


def avx256_snippets():
    s = []
    lane = ("vaddps", "vsubps", "vmulps", "vdivps", "vminps", "vmaxps", "vaddpd", "vsubpd", "vmulpd", "vdivpd", "vandps", "vandnps",
            "vorps", "vxorps", "vandpd", "vxorpd", "vunpcklps", "vunpckhps", "vunpcklpd", "vunpckhpd", "vhaddps", "vhsubpd", "vaddsubps",
            "vpaddb", "vpaddw", "vpaddd", "vpaddq", "vpsubb", "vpsubd", "vpsubq", "vpaddsw", "vpaddusb", "vpsubusw", "vpcmpeqb",
            "vpcmpeqd", "vpcmpeqq", "vpcmpgtb", "vpcmpgtd", "vpcmpgtq", "vpand", "vpandn", "vpor", "vpxor", "vpunpcklbw", "vpunpckhwd",
            "vpunpckldq", "vpunpckhqdq", "vpacksswb", "vpackuswb", "vpackssdw", "vpackusdw", "vpminsd", "vpmaxud", "vpminub", "vpmaxsw",
            "vpmullw", "vpmulhw", "vpmulld", "vpmuludq", "vpmuldq", "vpmaddwd", "vpmaddubsw", "vpmulhrsw", "vpsadbw", "vpavgb", "vpshufb",
            "vpsignb", "vpsignd", "vphaddd", "vphsubw", "vpsllvd", "vpsrlvq", "vpsravd", "vpermilps")
    for op in lane:
        s.append(f"{op} ymm0, ymm1, ymm2")
        s.append(f"{op} ymm3, ymm3, ymmword ptr [rcx+32]")
    for op in ("vsqrtps", "vsqrtpd", "vcvtdq2ps", "vcvtps2dq", "vcvttps2dq", "vmovaps", "vmovups", "vmovdqa", "vmovdqu", "vmovddup",
               "vmovshdup", "vmovsldup", "vpabsb", "vpabsw", "vpabsd"):
        s.append(f"{op} ymm0, ymm5")
        s.append(f"{op} ymm1, ymmword ptr [rcx+32]")
    s += ["vmovups ymmword ptr [rcx+64], ymm4", "vmovdqu ymmword ptr [rcx+64], ymm7", "vmovntps ymmword ptr [rcx+64], ymm2"]
    for op, imms in (("vblendps", (0x00, 0x5a, 0xf0, 0x0f, 0xa5)), ("vblendpd", (0, 5, 0xa, 0xf)), ("vpblendd", (0x3c, 0xc3, 0x81)),
                     ("vpblendw", (0x5a, 0xf0)), ("vshufps", (0x1b, 0xe4, 0x4e)), ("vshufpd", (0, 5, 0xa, 0xf)), ("vpalignr", (0, 4, 8, 15, 17)),
                     ("vmpsadbw", (0, 0x09, 0x2d, 0x3f)), ("vdpps", (0xff, 0xf1, 0x3c)), ("vcmpps", (0, 1, 2, 4, 13, 30)), ("vcmppd", (0, 1, 6, 17))):
        for imm in imms:
            s.append(f"{op} ymm0, ymm1, ymm2, {imm}")
    for op, imms in (("vpshufd", (0x1b, 0x4e)), ("vpshufhw", (0x1b,)), ("vpshuflw", (0xe4,)), ("vpermilps", (0x1b, 0x93)),
                     ("vpermilpd", (0, 5, 0xa, 0xf)), ("vroundps", (0, 1, 2, 3, 4)), ("vroundpd", (0, 3)), ("vpermq", (0x1b, 0x4e, 0xe4, 0x00)),
                     ("vpermpd", (0x93, 0x39)), ("vpsllw", (1, 15, 16)), ("vpsrld", (3, 31, 40)), ("vpsraw", (2, 16)), ("vpsrlq", (7, 63, 64)),
                     ("vpslldq", (1, 7, 16)), ("vpsrldq", (3, 15, 20))):
        for imm in imms:
            s.append(f"{op} ymm0, ymm1, {imm}")
    for op in ("vpsllw", "vpslld", "vpsllq", "vpsrlw", "vpsrld", "vpsrlq", "vpsraw", "vpsrad"):
        s.append(f"{op} ymm0, ymm1, xmm2")
        s.append(f"{op} ymm2, ymm1, xmm2")
    for imm in (0x00, 0x01, 0x10, 0x20, 0x31, 0x08, 0x80, 0x13, 0x32):
        s.append(f"vperm2f128 ymm0, ymm1, ymm2, {imm}")
        s.append(f"vperm2i128 ymm3, ymm4, ymmword ptr [rcx+32], {imm}")
    s += ["vpermd ymm0, ymm1, ymm2", "vpermps ymm0, ymm1, ymmword ptr [rcx+32]", "vpermd ymm1, ymm1, ymm1",
          "vinsertf128 ymm0, ymm1, xmm2, 0", "vinsertf128 ymm0, ymm1, xmm2, 1", "vinserti128 ymm3, ymm3, xmmword ptr [rcx+16], 1",
          "vextractf128 xmm0, ymm1, 1", "vextracti128 xmm0, ymm1, 0", "vextractf128 xmmword ptr [rcx+48], ymm5, 1",
          "vbroadcastss ymm0, xmm1", "vbroadcastss ymm0, dword ptr [rcx+4]", "vbroadcastsd ymm0, xmm1", "vbroadcastsd ymm2, qword ptr [rcx+8]",
          "vbroadcastf128 ymm0, xmmword ptr [rcx+16]", "vbroadcasti128 ymm4, xmmword ptr [rcx+32]",
          "vpbroadcastb ymm0, xmm1", "vpbroadcastw ymm0, word ptr [rcx+2]", "vpbroadcastd ymm0, xmm3", "vpbroadcastq ymm0, qword ptr [rcx+8]",
          "vcvtps2pd ymm0, xmm1", "vcvtps2pd ymm0, xmmword ptr [rcx+16]", "vcvtdq2pd ymm0, xmm1", "vcvtpd2ps xmm0, ymm1",
          "vcvtpd2ps xmm0, ymmword ptr [rcx+32]", "vcvttpd2dq xmm0, ymm1", "vcvtpd2dq xmm0, ymm1",
          "vcvtph2ps ymm0, xmm1", "vcvtph2ps xmm0, xmm1", "vcvtph2ps ymm2, xmmword ptr [rcx+16]", "vcvtph2ps xmm2, qword ptr [rcx+8]",
          "vcvtps2ph xmm0, ymm1, 0", "vcvtps2ph xmm0, ymm1, 1", "vcvtps2ph xmm0, ymm1, 2", "vcvtps2ph xmm0, ymm1, 3", "vcvtps2ph xmm0, ymm1, 4",
          "vcvtps2ph xmm0, xmm1, 0", "vcvtps2ph xmmword ptr [rcx+48], ymm2, 0", "vcvtps2ph qword ptr [rcx+48], xmm2, 3",
          "vmovmskps eax, ymm1", "vmovmskpd eax, ymm1", "vpmovmskb eax, ymm1", "vptest ymm0, ymm1", "vptest ymm2, ymm2",
          "vtestps ymm0, ymm1", "vtestpd ymm0, ymmword ptr [rcx+32]", "vzeroupper", "vzeroall",
          "vaddps xmm0, xmm1, xmm2", "vmovaps xmm3, xmm4", "vxorps xmm5, xmm5, xmm5", "vmovd xmm6, esi", "vpinsrd xmm7, xmm7, esi, 2",
          "vmovups xmm8, xmmword ptr [rcx+16]", "addps xmm9, xmm10", "movaps xmm11, xmm12",
          "vblendvps ymm0, ymm1, ymm2, ymm3", "vpblendvb ymm0, ymm1, ymmword ptr [rcx+32], ymm4",
          "vmaskmovps ymm0, ymm1, ymmword ptr [rcx+32]", "vmaskmovps ymmword ptr [rcx+64], ymm1, ymm2",
          "vpmaskmovd ymm0, ymm1, ymmword ptr [rcx+32]", "vpmaskmovq ymmword ptr [rcx+64], ymm1, ymm2"]
    for p in ("bw", "bd", "bq", "wd", "wq", "dq"):
        for sx in "sz":
            s.append(f"vpmov{sx}x{p} ymm0, xmm1")
    s += ["vpmovzxbw ymm0, xmmword ptr [rcx+16]", "vpmovsxwd ymm0, xmmword ptr [rcx+16]", "vpmovzxbd ymm0, qword ptr [rcx+8]",
          "vpmovsxbq ymm0, dword ptr [rcx+4]", "vpmovzxdq ymm2, xmmword ptr [rcx+16]"]
    for kind in ("vfmadd", "vfmsub", "vfnmadd", "vfnmsub", "vfmaddsub", "vfmsubadd"):
        for form in ("132", "213", "231"):
            for t in ("ps", "pd"):
                s.append(f"{kind}{form}{t} ymm0, ymm1, ymm2")
                s.append(f"{kind}{form}{t} xmm3, xmm4, xmm5")
            s.append(f"{kind}{form}ps ymm6, ymm7, ymmword ptr [rcx+32]")
    gb = "lea rdx, [rcx+64]\n"
    for g, ix, msk in (("vgatherdps", "ymm1", "ymm2"), ("vgatherdps", "xmm1", "xmm2"), ("vgatherqps", "ymm1", "xmm2"), ("vgatherqps", "xmm1", "xmm2"),
                       ("vgatherdpd", "xmm1", "ymm2"), ("vgatherqpd", "ymm1", "ymm2"), ("vpgatherdd", "ymm1", "ymm2"), ("vpgatherqq", "xmm1", "xmm2"),
                       ("vpgatherdq", "xmm1", "ymm2"), ("vpgatherqd", "ymm1", "xmm2")):
        d = "xmm0" if msk.startswith("x") else "ymm0"
        pre = f"vpand {'ymm' if ix.startswith('y') else 'xmm'}1, {'ymm' if ix.startswith('y') else 'xmm'}1, [rip+avxidxmask]\n" if False else ""
        s.append(f"{gb}vpxor xmm1, xmm1, xmm1\n{g} {d}, [rdx+{ix}*4], {msk}")
        s.append(f"{gb}vpcmpeqd ymm1, ymm1, ymm1\nvpsrld ymm1, ymm1, 29\n{g} {d}, [rdx+{ix}*8], {msk}")
    return s


def vex_snippets():
    s = []
    nds = ("addps", "subps", "mulps", "divps", "minps", "maxps", "addpd", "subpd", "mulpd", "divpd", "minpd", "maxpd",
           "andps", "andnps", "orps", "xorps", "andpd", "andnpd", "orpd", "xorpd", "pand", "pandn", "por", "pxor",
           "unpcklps", "unpckhps", "unpcklpd", "unpckhpd", "punpcklbw", "punpckhbw", "punpcklwd", "punpckhwd", "punpckldq",
           "punpckhdq", "punpcklqdq", "punpckhqdq", "paddb", "paddw", "paddd", "paddq", "psubb", "psubw", "psubd", "psubq",
           "pcmpeqb", "pcmpeqw", "pcmpeqd", "pcmpeqq", "pcmpgtb", "pcmpgtw", "pcmpgtd", "pcmpgtq", "paddsb", "paddsw",
           "paddusb", "paddusw", "psubsb", "psubsw", "psubusb", "psubusw", "pavgb", "pavgw", "pminub", "pmaxub", "pminsw",
           "pmaxsw", "pminsd", "pmaxsd", "pminud", "pmaxud", "pminsb", "pmaxsb", "pminuw", "pmaxuw", "pmullw", "pmulhw",
           "pmulhuw", "pmulld", "pmuludq", "pmuldq", "pmaddwd", "pmaddubsw", "pmulhrsw", "psadbw", "packsswb", "packuswb",
           "packssdw", "packusdw", "pshufb", "psignb", "psignw", "psignd", "phaddw", "phaddd", "phsubw", "phsubd", "phaddsw",
           "phsubsw", "haddps", "hsubps", "haddpd", "hsubpd", "addsubps", "addsubpd", "psllw", "pslld", "psllq", "psrlw",
           "psrld", "psrlq", "psraw", "psrad", "aesenc", "aesenclast", "aesdec", "aesdeclast", "pmaddwd")
    for op in nds:
        s += [f"v{op} xmm0, xmm1, xmm2", f"v{op} xmm3, xmm4, xmmword ptr [rcx+32]", f"v{op} xmm5, xmm6, xmm5", f"v{op} xmm7, xmm7, xmm7"]
    for op in ("addss", "subss", "mulss", "divss", "minss", "maxss", "sqrtss", "rcpss", "rsqrtss", "cvtss2sd"):
        s += [f"v{op} xmm0, xmm1, xmm2", f"v{op} xmm3, xmm4, dword ptr [rcx+4]", f"v{op} xmm5, xmm6, xmm5"]
    for op in ("addsd", "subsd", "mulsd", "divsd", "minsd", "maxsd", "sqrtsd", "cvtsd2ss"):
        s += [f"v{op} xmm0, xmm1, xmm2", f"v{op} xmm3, xmm4, qword ptr [rcx+8]", f"v{op} xmm5, xmm6, xmm5"]
    for op in ("sqrtps", "sqrtpd", "rcpps", "rsqrtps", "cvtdq2ps", "cvtps2dq", "cvttps2dq", "cvtps2pd", "cvtpd2ps",
               "cvtdq2pd", "cvttpd2dq", "cvtpd2dq", "pabsb", "pabsw", "pabsd", "movddup", "movshdup", "movsldup",
               "pmovzxbw", "pmovzxbd", "pmovzxbq", "pmovzxwd", "pmovzxwq", "pmovzxdq", "pmovsxbw", "pmovsxbd", "pmovsxbq",
               "pmovsxwd", "pmovsxwq", "pmovsxdq", "aesimc", "movaps", "movups", "movapd", "movupd", "movdqa", "movdqu"):
        s.append(f"v{op} xmm0, xmm1")
    s += ["vmovups xmm0, xmmword ptr [rcx+3]", "vmovups xmmword ptr [rcx+5], xmm1", "vmovaps xmmword ptr [rcx+16], xmm2",
          "vmovdqu xmm0, xmmword ptr [rcx+7]", "vmovdqa xmmword ptr [rcx+16], xmm3", "vmovapd xmm0, xmmword ptr [rcx+16]",
          "vmovupd xmmword ptr [rcx+1], xmm4", "vlddqu xmm0, xmmword ptr [rcx+1]", "vmovntps xmmword ptr [rcx+16], xmm1",
          "vmovntpd xmmword ptr [rcx+16], xmm1", "vmovntdq xmmword ptr [rcx+16], xmm1", "vmovntdqa xmm0, xmmword ptr [rcx+16]",
          "vmovss xmm0, dword ptr [rcx+4]", "vmovss dword ptr [rcx+4], xmm1", "vmovss xmm0, xmm1, xmm2", "vmovss xmm3, xmm4, xmm3",
          "vmovsd xmm0, qword ptr [rcx+8]", "vmovsd qword ptr [rcx+8], xmm1", "vmovsd xmm0, xmm1, xmm2",
          "vmovd xmm0, esi", "vmovd eax, xmm1", "vmovd xmm0, dword ptr [rcx+4]", "vmovd dword ptr [rcx+4], xmm1",
          "vmovq xmm0, rsi", "vmovq rax, xmm1", "vmovq xmm0, xmm1", "vmovq xmm0, qword ptr [rcx+8]", "vmovq qword ptr [rcx+8], xmm1",
          "vmovlps xmm0, xmm1, qword ptr [rcx+8]", "vmovhps xmm0, xmm1, qword ptr [rcx+8]", "vmovlpd xmm0, xmm1, qword ptr [rcx+8]",
          "vmovhpd xmm0, xmm1, qword ptr [rcx+8]", "vmovlps qword ptr [rcx+8], xmm1", "vmovhps qword ptr [rcx+8], xmm1",
          "vmovhlps xmm0, xmm1, xmm2", "vmovlhps xmm0, xmm1, xmm2", "vmovddup xmm0, qword ptr [rcx+8]",
          "vmovmskps eax, xmm1", "vmovmskpd eax, xmm1", "vpmovmskb eax, xmm1", "vptest xmm0, xmm1", "vptest xmm0, xmmword ptr [rcx+32]",
          "vtestps xmm0, xmm1", "vtestpd xmm0, xmm1", "vtestps xmm2, xmmword ptr [rcx+32]",
          "vcomiss xmm0, xmm1", "vucomiss xmm0, dword ptr [rcx+4]", "vcomisd xmm0, xmm1", "vucomisd xmm0, qword ptr [rcx+8]",
          "vcvtsi2ss xmm0, xmm1, esi", "vcvtsi2ss xmm0, xmm1, rsi", "vcvtsi2sd xmm0, xmm1, esi", "vcvtsi2sd xmm0, xmm1, rsi",
          "vcvtsi2ss xmm0, xmm1, dword ptr [rcx+4]", "vcvttss2si eax, xmm1", "vcvttss2si rax, xmm1", "vcvtss2si eax, xmm1",
          "vcvttsd2si eax, xmm1", "vcvtsd2si rax, xmm1", "vcvttss2si eax, dword ptr [rcx+4]",
          "vblendvps xmm0, xmm1, xmm2, xmm3", "vblendvpd xmm0, xmm1, xmm2, xmm3", "vpblendvb xmm0, xmm1, xmm2, xmm3",
          "vblendvps xmm0, xmm1, xmmword ptr [rcx+32], xmm0", "vpblendvb xmm4, xmm4, xmmword ptr [rcx+32], xmm5",
          "vbroadcastss xmm0, dword ptr [rcx+4]", "vbroadcastss xmm0, xmm1", "vpbroadcastb xmm0, xmm1", "vpbroadcastw xmm0, xmm1",
          "vpbroadcastd xmm0, xmm1", "vpbroadcastq xmm0, xmm1", "vpbroadcastd xmm0, dword ptr [rcx+4]", "vpbroadcastb xmm0, byte ptr [rcx+3]",
          "vpermilps xmm0, xmm1, xmm2", "vpermilpd xmm0, xmm1, xmm2", "vpermilps xmm0, xmm1, xmmword ptr [rcx+32]",
          "vmaskmovps xmm0, xmm1, xmmword ptr [rcx+16]", "vmaskmovpd xmm0, xmm1, xmmword ptr [rcx+16]",
          "vmaskmovps xmmword ptr [rcx+16], xmm1, xmm2", "vmaskmovpd xmmword ptr [rcx+16], xmm1, xmm2",
          "vpmaskmovd xmm0, xmm1, xmmword ptr [rcx+16]", "vpmaskmovq xmmword ptr [rcx+16], xmm1, xmm2",
          "vpsllvd xmm0, xmm1, xmm2", "vpsrlvd xmm0, xmm1, xmm2", "vpsravd xmm0, xmm1, xmm2", "vpsllvq xmm0, xmm1, xmm2",
          "vpsrlvq xmm0, xmm1, xmm2", "vpsllvd xmm0, xmm1, xmmword ptr [rcx+32]",
          "vzeroupper", "vaddps xmm0, xmm1, xmm2\nvzeroupper", "vzeroall", "vstmxcsr dword ptr [rcx+4]",
          "vpinsrb xmm0, xmm1, esi, 9", "vpinsrw xmm0, xmm1, esi, 5", "vpinsrd xmm0, xmm1, esi, 2", "vpinsrq xmm0, xmm1, rsi, 1",
          "vpinsrd xmm0, xmm1, dword ptr [rcx+4], 3", "vpextrb eax, xmm1, 11", "vpextrw eax, xmm1, 6", "vpextrd eax, xmm1, 3",
          "vpextrq rax, xmm1, 1", "vextractps eax, xmm1, 2", "vextractps dword ptr [rcx+4], xmm1, 1",
          "vpclmulqdq xmm0, xmm1, xmm2, 0x10", "vaeskeygenassist xmm0, xmm1, 0x36"]
    for imm in (0x00, 0x1b, 0x4e, 0xe4, 0x93):
        s += [f"vshufps xmm0, xmm1, xmm2, {imm}", f"vshufps xmm3, xmm4, xmmword ptr [rcx+32], {imm}", f"vpshufd xmm0, xmm1, {imm}",
              f"vpshuflw xmm0, xmm1, {imm}", f"vpshufhw xmm0, xmm1, {imm}", f"vpermilps xmm0, xmm1, {imm}", f"vpermilpd xmm0, xmm1, {imm & 3}",
              f"vpblendw xmm0, xmm1, xmm2, {imm}", f"vblendps xmm0, xmm1, xmm2, {imm & 15}", f"vblendpd xmm0, xmm1, xmm2, {imm & 3}",
              f"vpblendd xmm0, xmm1, xmm2, {imm & 15}", f"vinsertps xmm0, xmm1, xmm2, {imm}", f"vshufpd xmm0, xmm1, xmm2, {imm & 3}"]
    for imm in (0, 1, 4, 7, 15, 16, 20):
        s += [f"vpalignr xmm0, xmm1, xmm2, {imm}", f"vpslldq xmm0, xmm1, {imm}", f"vpsrldq xmm0, xmm1, {imm}"]
    for op in ("psllw", "pslld", "psllq", "psrlw", "psrld", "psrlq", "psraw", "psrad"):
        for imm in (0, 1, 7, 15, 31, 33):
            s.append(f"v{op} xmm0, xmm1, {imm}")
    for imm in range(8):
        s.append(f"vmpsadbw xmm0, xmm1, xmm2, {imm}")
    for imm in range(4):
        s += [f"vroundps xmm0, xmm1, {imm}", f"vroundpd xmm0, xmm1, {imm}", f"vroundss xmm0, xmm1, xmm2, {imm}", f"vroundsd xmm0, xmm1, xmm2, {imm}"]
    for pred in range(32):
        s += [f"vcmpps xmm0, xmm1, xmm2, {pred}", f"vcmppd xmm0, xmm1, xmm2, {pred}", f"vcmpss xmm0, xmm1, xmm2, {pred}",
              f"vcmpsd xmm0, xmm1, xmm2, {pred}"]
    s += ["vcmpltps xmm0, xmm1, xmmword ptr [rcx+32]", "vcmpnless xmm0, xmm1, dword ptr [rcx+4]", "vcmpunordss xmm0, xmm1, xmm2",
          "vcmpeqsd xmm0, xmm1, qword ptr [rcx+8]", "vcmpgtps xmm0, xmm1, xmm2", "vcmpneq_oqpd xmm0, xmm1, xmm2"]
    for kind in ("fmadd", "fmsub", "fnmadd", "fnmsub"):
        for form in ("132", "213", "231"):
            for suff, w in (("ps", "xmmword"), ("pd", "xmmword"), ("ss", "dword"), ("sd", "qword")):
                op = f"v{kind}{form}{suff}"
                s += [f"{op} xmm0, xmm1, xmm2", f"{op} xmm3, xmm4, {w} ptr [rcx+32]", f"{op} xmm5, xmm5, xmm6"]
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
    if os.environ.get("Y0_ISA_NATIVE_ONLY"):
        texts = []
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
    extra = {}
    abic = ["mov r10, rcx\nlea r11, [rdx+1]\nmov rsi, r9\ncall 1f\nlea rax, [r12+rsi]\nadd rax, r13\nret\n.org 0x40\n1:\nadd r12, r10\nmov rsi, r11\nmov r13, r12\nret",
            "mov r10, rcx\nmov r12, r8\ncall 1f\nlea rax, [r12+r10]\nret\n.org 0x40\n1:\nlea r12, [r12+r10*2]\nxor r10d, r10d\nret"]
    if not only or "abicall" in only:
        cbase = (len(img.mem) + SLOT - 1) // SLOT * SLOT
        img.mem = bytearray(img.mem) + bytearray(cbase - len(img.mem) + SLOT * len(abic))
        img.text = (".text", img.text[1], cbase + SLOT * len(abic) - img.text[1], img.text[3])
        for k, text in enumerate(abic):
            b = assemble(".org 0\n" + text)
            o = cbase + k * SLOT
            if b is None:
                bad_asm.append(text)
                continue
            img.mem[o:o + len(b)] = b
            known |= {o, o + 0x40}
            fl.abi_calls = True
            res = fl.lift_synthetic(o, known)
            fl.abi_calls = False
            hres = fl.lift_synthetic(o + 0x40, known)
            if not res or res[1] or not hres or hres[1]:
                unsupported.append((text, "abicall lift failed"))
                continue
            extra[o + 0x40] = hres[0]
            entries.append({"rva": o, "src": res[0], "insns": res[2], "name": "abicall custom convention helper: " + text.replace("\n", "; ")})
    rng = random.Random(seed)
    tot, reasons, per = harness.run_campaign(bytes(img.mem), entries, iters, rng, tag="isa", extra=extra)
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
