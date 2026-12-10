import re
import capstone
from capstone import x86_const as X

from y0pe import Image

R64 = {
    X.X86_REG_RAX: "rax", X.X86_REG_RCX: "rcx", X.X86_REG_RDX: "rdx", X.X86_REG_RBX: "rbx",
    X.X86_REG_RSP: "rsp", X.X86_REG_RBP: "rbp", X.X86_REG_RSI: "rsi", X.X86_REG_RDI: "rdi",
    X.X86_REG_R8: "r8", X.X86_REG_R9: "r9", X.X86_REG_R10: "r10", X.X86_REG_R11: "r11",
    X.X86_REG_R12: "r12", X.X86_REG_R13: "r13", X.X86_REG_R14: "r14", X.X86_REG_R15: "r15",
    X.X86_REG_RIP: "rip",
}
R32 = {
    X.X86_REG_EAX: ("rax", 0), X.X86_REG_ECX: ("rcx", 0), X.X86_REG_EDX: ("rdx", 0), X.X86_REG_EBX: ("rbx", 0),
    X.X86_REG_ESP: ("rsp", 0), X.X86_REG_EBP: ("rbp", 0), X.X86_REG_ESI: ("rsi", 0), X.X86_REG_EDI: ("rdi", 0),
    X.X86_REG_R8D: ("r8", 0), X.X86_REG_R9D: ("r9", 0), X.X86_REG_R10D: ("r10", 0), X.X86_REG_R11D: ("r11", 0),
    X.X86_REG_R12D: ("r12", 0), X.X86_REG_R13D: ("r13", 0), X.X86_REG_R14D: ("r14", 0), X.X86_REG_R15D: ("r15", 0),
}
R16 = {
    X.X86_REG_AX: ("rax", 0), X.X86_REG_CX: ("rcx", 0), X.X86_REG_DX: ("rdx", 0), X.X86_REG_BX: ("rbx", 0),
    X.X86_REG_SP: ("rsp", 0), X.X86_REG_BP: ("rbp", 0), X.X86_REG_SI: ("rsi", 0), X.X86_REG_DI: ("rdi", 0),
    X.X86_REG_R8W: ("r8", 0), X.X86_REG_R9W: ("r9", 0), X.X86_REG_R10W: ("r10", 0), X.X86_REG_R11W: ("r11", 0),
    X.X86_REG_R12W: ("r12", 0), X.X86_REG_R13W: ("r13", 0), X.X86_REG_R14W: ("r14", 0), X.X86_REG_R15W: ("r15", 0),
}
R8L = {
    X.X86_REG_AL: ("rax", 0), X.X86_REG_CL: ("rcx", 0), X.X86_REG_DL: ("rdx", 0), X.X86_REG_BL: ("rbx", 0),
    X.X86_REG_SPL: ("rsp", 0), X.X86_REG_BPL: ("rbp", 0), X.X86_REG_SIL: ("rsi", 0), X.X86_REG_DIL: ("rdi", 0),
    X.X86_REG_R8B: ("r8", 0), X.X86_REG_R9B: ("r9", 0), X.X86_REG_R10B: ("r10", 0), X.X86_REG_R11B: ("r11", 0),
    X.X86_REG_R12B: ("r12", 0), X.X86_REG_R13B: ("r13", 0), X.X86_REG_R14B: ("r14", 0), X.X86_REG_R15B: ("r15", 0),
}
R8H = {X.X86_REG_AH: "rax", X.X86_REG_CH: "rcx", X.X86_REG_DH: "rdx", X.X86_REG_BH: "rbx"}
XMM = {getattr(X, f"X86_REG_XMM{i}"): i for i in range(16)}
MMX = {getattr(X, f"X86_REG_MM{i}"): i for i in range(8)}
TMPX = [X.X86_REG_XMM16, X.X86_REG_XMM17, X.X86_REG_XMM18]
XMM.update({r: 16 + k for k, r in enumerate(TMPX)})
YMM = {getattr(X, f"X86_REG_YMM{i}"): i for i in range(16)}
XMMREG = {i: getattr(X, f"X86_REG_XMM{i}") for i in range(16)}
YMM_IMM_SHIFT = {"vblendps": 4, "vpblendd": 4, "vblendpd": 2, "vshufpd": 2, "vpermilpd": 2, "vmpsadbw": 3}
VEX_NO_XDEST = {"vptest", "vtestps", "vtestpd", "vcomiss", "vucomiss", "vcomisd", "vucomisd", "vzeroupper", "vzeroall", "vldmxcsr", "vstmxcsr"}
MMX_LANE = {"paddb", "paddw", "paddd", "paddq", "psubb", "psubw", "psubd", "psubq", "paddsb", "paddsw", "paddusb", "paddusw",
            "psubsb", "psubsw", "psubusb", "psubusw", "pcmpeqb", "pcmpeqw", "pcmpeqd", "pcmpgtb", "pcmpgtw", "pcmpgtd",
            "pmullw", "pmulhw", "pmulhuw", "pmuludq", "pmaddwd", "psadbw", "pavgb", "pavgw", "pminub", "pmaxub", "pminsw",
            "pmaxsw", "pand", "pandn", "por", "pxor", "psllw", "pslld", "psllq", "psrlw", "psrld", "psrlq", "psraw", "psrad",
            "punpcklbw", "punpcklwd", "punpckldq", "pabsb", "pabsw", "pabsd", "pmaddubsw", "pmulhrsw", "psignb", "psignw",
            "psignd", "pinsrw", "pextrw", "pmovmskb", "pshufw"}
MMX_HI = {"punpckhbw", "punpckhwd", "punpckhdq"}
MMX_PAIR = {"packsswb", "packuswb", "packssdw", "phaddw", "phaddd", "phaddsw", "phsubw", "phsubd", "phsubsw"}


VEX_UNARY = {"vmovaps", "vmovups", "vmovapd", "vmovupd", "vmovdqa", "vmovdqu", "vlddqu", "vmovntps", "vmovntpd", "vmovntdq",
             "vmovntdqa", "vmovd", "vmovq", "vmovddup", "vmovshdup", "vmovsldup", "vsqrtps", "vsqrtpd", "vrsqrtps", "vrcpps",
             "vcvtdq2ps", "vcvtps2dq", "vcvttps2dq", "vcvtps2pd", "vcvtpd2ps", "vcvtdq2pd", "vcvttpd2dq", "vcvtpd2dq",
             "vpshufd", "vpshuflw", "vpshufhw", "vpabsb", "vpabsw", "vpabsd", "vptest", "vcomiss", "vucomiss", "vcomisd",
             "vucomisd", "vcvtss2si", "vcvtsd2si", "vcvttss2si", "vcvttsd2si", "vmovmskps", "vmovmskpd", "vpmovmskb",
             "vextractps", "vpextrb", "vpextrw", "vpextrd", "vpextrq", "vroundps", "vroundpd", "vaesimc", "vaeskeygenassist",
             "vmaskmovdqu", "vmovss", "vmovsd", "vmovlps", "vmovhps", "vmovlpd", "vmovhpd"} | {f"vpmov{s}x{p}" for s in "sz" for p in ("bw", "bd", "bq", "wd", "wq", "dq")}
AVX_PRED = ["eq", "lt", "le", "unord", "neq", "nlt", "nle", "ord", "eq_uq", "nge", "ngt", "false", "neq_oq", "ge", "gt", "true",
            "eq_os", "lt_oq", "le_oq", "unord_s", "neq_us", "nlt_uq", "nle_uq", "ord_s", "eq_us", "nge_uq", "ngt_uq", "false_os",
            "neq_os", "ge_oq", "gt_oq", "true_us"]
LEGACY_PREFIX = {0x66, 0x67, 0xf2, 0xf3, 0x2e, 0x3e, 0x26, 0x36, 0x64, 0x65}


class _Op:
    def __init__(self, type, reg=0, imm=0, size=16, mem=None):
        self.type, self.reg, self.imm, self.size, self.mem = type, reg, imm, size, mem


class _MemOff:
    def __init__(self, m, off, index=None):
        self.base, self.scale, self.disp, self.segment = m.base, m.scale, m.disp + off, m.segment
        self.index = m.index if index is None else index


class _Insn:
    def __init__(self, insn, mnemonic, operands):
        self.mnemonic, self.operands = mnemonic, operands
        self.address, self.size, self.prefix = insn.address, insn.size, insn.prefix
        self.bytes = getattr(insn, "bytes", b"")

CC = {
    "o": "(F&Y0_OF)", "no": "(!(F&Y0_OF))",
    "b": "(F&Y0_CF)", "ae": "(!(F&Y0_CF))",
    "e": "(F&Y0_ZF)", "ne": "(!(F&Y0_ZF))",
    "be": "((F&Y0_CF)||(F&Y0_ZF))", "a": "(!(F&Y0_CF)&&!(F&Y0_ZF))",
    "s": "(F&Y0_SF)", "ns": "(!(F&Y0_SF))",
    "p": "(F&Y0_PF)", "np": "(!(F&Y0_PF))",
    "l": "(!!(F&Y0_SF)!=!!(F&Y0_OF))", "ge": "(!!(F&Y0_SF)==!!(F&Y0_OF))",
    "le": "((F&Y0_ZF)||(!!(F&Y0_SF)!=!!(F&Y0_OF)))", "g": "(!(F&Y0_ZF)&&(!!(F&Y0_SF)==!!(F&Y0_OF)))",
}
MASK = {1: "0xffULL", 2: "0xffffULL", 4: "0xffffffffULL", 8: "~0ULL"}
UT = {1: "uint8_t", 2: "uint16_t", 4: "uint32_t", 8: "uint64_t"}
ST = {1: "int8_t", 2: "int16_t", 4: "int32_t", 8: "int64_t"}


X87_OPS = {"fld", "fild", "fst", "fstp", "fist", "fistp", "fisttp", "fxch", "fchs", "fabs", "fsqrt", "frndint", "fsin", "fcos",
           "fsincos", "fptan", "fpatan", "fyl2x", "fyl2xp1", "f2xm1", "fprem", "fprem1", "fxam", "fxtract", "fstpnce", "fcmovb", "fcmove", "fcmovbe", "fcmovu", "fcmovnb", "fcmovne", "fcmovnbe", "fcmovnu", "fscale", "fincstp", "fdecstp", "ffree", "ffreep", "fldz", "fld1", "fldpi", "fldl2e", "fldln2", "fldlg2", "fldl2t",
           "fadd", "faddp", "fiadd", "fsub", "fsubp", "fisub", "fsubr", "fsubrp", "fisubr", "fmul", "fmulp", "fimul",
           "fdiv", "fdivp", "fidiv", "fdivr", "fdivrp", "fidivr", "fcom", "fcomp", "fcompp", "fucom", "fucomp",
           "fucompp", "ficom", "ficomp", "ftst", "fcomi", "fcomip", "fucomi", "fucomip", "fcompi", "fucompi", "fnstsw", "fstsw"}


class Unsupported(Exception):
    def __init__(self, what):
        super().__init__(what)
        self.what = what


class Lifter:
    def __init__(self, img):
        self.dead_flags = False
        self.live_flags = None
        self.img = img
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.md.detail = True
        self.lv = False
        self.plain = set()
        self.ro_plain = False

    def gpr(self, reg):
        if reg in R64:
            return (R64[reg], 8)
        if reg in R32:
            return (R32[reg][0], 4)
        if reg in R16:
            return (R16[reg][0], 2)
        if reg in R8L:
            return (R8L[reg][0], 1)
        if reg in R8H:
            return (R8H[reg], -1)
        return None

    def rd_reg(self, reg):
        g = self.gpr(reg)
        if g:
            name, sz = g
            if sz == -1:
                return f"((c->{name}>>8)&0xff)"
            if sz == 8:
                return f"c->{name}"
            return f"(c->{name}&{MASK[sz]})"
        raise Unsupported(f"rd reg {self.md.reg_name(reg)}")

    def wr_reg(self, reg, expr):
        g = self.gpr(reg)
        if not g:
            raise Unsupported(f"wr reg {self.md.reg_name(reg)}")
        name, sz = g
        if sz == 8:
            return f"c->{name}=(uint64_t)({expr});"
        if sz == 4:
            return f"c->{name}=(uint32_t)({expr});"
        if sz == -1:
            return f"c->{name}=(c->{name}&~0xff00ULL)|((((uint64_t)({expr}))&0xff)<<8);"
        return f"c->{name}=(c->{name}&~{MASK[sz]})|(((uint64_t)({expr}))&{MASK[sz]});"

    def addr(self, op, insn):
        m = op.mem
        parts = []
        mark = "@P@" if insn.address in self.plain else ""
        if m.base == X.X86_REG_RIP:
            tgt = (insn.address + insn.size + m.disp) & 0xFFFFFFFFFFFFFFFF
            parts.append(f"0x{tgt:x}ULL")
            if self.ro_plain and not m.segment and self.img.is_ro(tgt - self.img.base):
                mark = "@P@"
        else:
            if m.base:
                parts.append(f"c->{R64[m.base]}" if m.base in R64 else self.rd_reg(m.base))
            if m.index and m.index not in (X.X86_REG_RIZ, X.X86_REG_EIZ):
                parts.append(f"({self.rd_reg(m.index)}*{m.scale})")
            if m.disp or not parts:
                parts.append(f"(int64_t){m.disp}")
        if m.segment == X.X86_REG_GS:
            parts.append("c->gs_base")
        elif m.segment == X.X86_REG_FS:
            parts.append("c->fs_base")
        return "(" + mark + "+".join(parts) + ")"

    def x87(self, m, ops, insn):
        def a(o):
            return self.addr(o, insn).replace("@P@", "")

        def st(i):
            return f"(*y0_st(c,{i}))"

        def sti(o):
            return o.reg - X.X86_REG_ST0

        ity = {2: "int16_t", 4: "int32_t", 8: "int64_t"}

        def load(o, integer=False):
            if integer:
                return f"(double)Y0_LD({ity[o.size]},{a(o)})"
            if o.size == 4:
                return f"(double)Y0_LD(float,{a(o)})"
            if o.size == 8:
                return f"Y0_LD(double,{a(o)})"
            if o.size == 10:
                return f"y0_ld80((const void*)({a(o)}))"
            raise Unsupported(f"x87 load size {o.size}")

        if m == "fstpnce":
            m = "fstp"
        mems = [o for o in ops if o.type == X.X86_OP_MEM]
        regs = [sti(o) for o in ops if o.type == X.X86_OP_REG]
        if m.startswith("fcmov"):
            cc = {"b": "b", "e": "e", "be": "be", "u": "p", "nb": "ae", "ne": "ne", "nbe": "a", "nu": "np"}[m[5:]]
            j = regs[-1] if regs else 1
            return [f"{{uint64_t F=c->rflags;if({CC[cc]}){st(0)}={st(j)};}}"]
        if m == "fxtract":
            return [f"{{double _x={st(0)};int _e=0;double _s,_ex;if(_x!=_x){{_s=_x;_ex=_x;}}else if(__builtin_isinf(_x)){{_s=_x;_ex=__builtin_inf();}}"
                    f"else if(_x==0){{_s=_x;_ex=-__builtin_inf();}}else{{_s=__builtin_frexp(_x,&_e)*2.0;_ex=(double)(_e-1);}}{st(0)}=_ex;y0_fpush(c,_s);}}"]
        consts = {"fldz": "0.0", "fld1": "1.0", "fldpi": "3.141592653589793", "fldl2e": "1.4426950408889634",
                  "fldln2": "0.6931471805599453", "fldlg2": "0.3010299956639812", "fldl2t": "3.321928094887362"}
        if m in consts:
            return [f"y0_fpush(c,{consts[m]});"]
        if m == "fld":
            if mems:
                return [f"{{double _t={load(mems[0])};y0_fpush(c,_t);}}"]
            return [f"{{double _t={st(regs[0])};y0_fpush(c,_t);}}"]
        if m == "fild":
            return [f"{{double _t={load(mems[0], True)};y0_fpush(c,_t);}}"]
        if m in ("fst", "fstp"):
            pop = "y0_fpop(c);" if m == "fstp" else ""
            if mems:
                o = mems[0]
                if o.size == 4:
                    return [f"Y0_ST(float,{a(o)},(float){st(0)});{pop}"]
                if o.size == 8:
                    return [f"Y0_ST(double,{a(o)},{st(0)});{pop}"]
                if o.size == 10:
                    return [f"y0_st80((void*)({a(o)}),{st(0)});{pop}"]
                raise Unsupported(f"x87 store size {o.size}")
            return [f"{st(regs[0])}={st(0)};{pop}"]
        if m in ("fist", "fistp", "fisttp"):
            o = mems[0]
            t = ity[o.size]
            pop = "" if m == "fist" else "y0_fpop(c);"
            return [f"Y0_ST({t},{a(o)},({t})y0_f2i({st(0)},{o.size * 8},{'1' if m == 'fisttp' else '4+((Y0_FCW(c)>>10)&3)'}));{pop}"]
        if m == "fxch":
            i = regs[0] if regs else 1
            if len(regs) == 2:
                i = regs[1] if regs[0] == 0 else regs[0]
            return [f"{{double _t={st(0)};{st(0)}={st(i)};{st(i)}=_t;}}"]
        un = {"fchs": "-{0}", "fabs": "__builtin_fabs({0})", "fsqrt": "__builtin_sqrt({0})", "frndint": "y0_frnd({0},(Y0_FCW(c)>>10)&3)",
              "fsin": "__builtin_sin({0})", "fcos": "__builtin_cos({0})"}
        if m in un:
            return [f"{st(0)}={un[m].format(st(0))};"]
        if m == "fsincos":
            return [f"{{double _x={st(0)};{st(0)}=__builtin_sin(_x);y0_fpush(c,__builtin_cos(_x));}}"]
        if m == "fptan":
            return [f"{st(0)}=__builtin_tan({st(0)});y0_fpush(c,1.0);"]
        if m == "fpatan":
            return [f"{st(1)}=__builtin_atan2({st(1)},{st(0)});y0_fpop(c);"]
        if m == "fyl2x":
            return [f"{st(1)}={st(1)}*__builtin_log2({st(0)});y0_fpop(c);"]
        if m == "fyl2xp1":
            return [f"{st(1)}={st(1)}*(__builtin_log1p({st(0)})*1.44269504088896340736);y0_fpop(c);"]
        if m in ("fprem", "fprem1"):
            fn = "__builtin_fmod" if m == "fprem" else "__builtin_remainder"
            q = "__builtin_trunc" if m == "fprem" else "__builtin_rint"
            return [f"{{double _a={st(0)},_b={st(1)};uint16_t* _sw=(uint16_t*)(c->x87+68);uint64_t _q=0;"
                    f"if(_b!=0&&_a==_a&&_b==_b&&!__builtin_isinf(_a)){{double _qq={q}(_a/_b);_q=(uint64_t)__builtin_fmod(__builtin_fabs(_qq),8.0);}}"
                    f"{st(0)}={fn}(_a,_b);*_sw=(uint16_t)((*_sw&~0x4700)|((_q&4)?0x100:0)|((_q&2)?0x4000:0)|((_q&1)?0x200:0));}}"]
        if m == "fxam":
            return [f"{{double _x={st(0)};uint16_t* _sw=(uint16_t*)(c->x87+68);uint16_t _f;"
                    f"if(_x!=_x)_f=0x100;else if(__builtin_isinf(_x))_f=0x500;else if(_x==0)_f=0x4000;else _f=0x400;"
                    f"if(__builtin_signbit(_x))_f|=0x200;*_sw=(uint16_t)((*_sw&~0x4700)|_f);}}"]
        if m == "f2xm1":
            return [f"{st(0)}=__builtin_expm1({st(0)}*0.69314718055994530942);"]
        if m == "fscale":
            return [f"{st(0)}=__builtin_ldexp({st(0)},(int)__builtin_trunc({st(1)}));"]
        if m in ("fnstsw", "fstsw"):
            return [self.wr(ops[0], insn, "(((*(uint16_t*)(c->x87+68))&~0x3800)|(Y0_FTOP(c)<<11))", 2)]
        if m in ("fcomi", "fcomip", "fucomi", "fucomip", "fcompi", "fucompi"):
            j = regs[-1] if regs and regs[-1] else 1
            pop = "y0_fpop(c);" if "p" in m[3:] else ""
            return [f"{{double _a={st(0)},_b={st(j)};c->rflags&=~(Y0_ZF|Y0_PF|Y0_CF|Y0_SF|Y0_OF|Y0_AF);"
                    f"if(_a!=_a||_b!=_b)c->rflags|=(Y0_ZF|Y0_PF|Y0_CF);else if(_a<_b)c->rflags|=Y0_CF;else if(_a==_b)c->rflags|=Y0_ZF;c->fundef=0;}}{pop}"]
        if m in ("fcom", "fcomp", "fcompp", "fucom", "fucomp", "fucompp", "ficom", "ficomp", "ftst"):
            if m == "ftst":
                b = "0.0"
            elif mems:
                b = load(mems[0], m.startswith("fi"))
            else:
                b = st(regs[-1] if regs and regs[-1] else 1)
            n = 2 if m.endswith("pp") else 1 if m.endswith("p") else 0
            return [f"{{double _a={st(0)},_b={b};(*(uint16_t*)(c->x87+68))=((*(uint16_t*)(c->x87+68))&~0x4500)|(_a!=_a||_b!=_b?0x4500:_a<_b?0x100:_a==_b?0x4000:0);}}" + "y0_fpop(c);" * n]
        if m in ("fincstp", "fdecstp"):
            return [f"Y0_FTOP(c)=(Y0_FTOP(c){'+' if m == 'fincstp' else '-'}1)&7;"]
        if m in ("ffree", "ffreep"):
            return ["y0_fpop(c);"] if m == "ffreep" else [";"]
        base = m.rstrip("p") if m not in ("fsubrp", "fdivrp") else m[:-1]
        pop = m.endswith("p") and base != m
        integer = base.startswith("fi")
        core = base[2:] if integer else base[1:]
        rev = core.endswith("r")
        core = core[:-1] if rev else core
        sym = {"add": "+", "sub": "-", "mul": "*", "div": "/"}.get(core)
        if sym is None:
            raise Unsupported(f"x87 {m}")
        if mems:
            src = load(mems[0], integer)
            d = st(0)
            return [f"{{double _s={src};{d}={'_s' + sym + d if rev else d + sym + '_s'};}}"]
        if not regs:
            dst, srcr = 1, 0
        elif len(regs) == 1:
            dst, srcr = (regs[0], 0) if pop else (0, regs[0])
        else:
            dst, srcr = regs
        d, s_ = st(dst), st(srcr)
        expr = f"{s_}{sym}{d}" if rev else f"{d}{sym}{s_}"
        return [f"{d}={expr};" + ("y0_fpop(c);" if pop else "")]

    def rd(self, op, insn, sz=None):
        if op.type == X.X86_OP_REG:
            if op.reg in XMM:
                raise Unsupported("xmm as gpr read")
            return self.rd_reg(op.reg)
        if op.type == X.X86_OP_IMM:
            return f"0x{op.imm & 0xffffffffffffffff:x}ULL"
        if op.type == X.X86_OP_MEM:
            sz = sz or op.size
            if self.lv:
                return f"((uint64_t)({UT[sz]})_lv)"
            return f"Y0_LD({UT[sz]},{self.addr(op, insn)})"
        raise Unsupported("rd operand")

    def wr(self, op, insn, expr, sz=None):
        if op.type == X.X86_OP_REG:
            return self.wr_reg(op.reg, expr)
        if op.type == X.X86_OP_MEM:
            sz = sz or op.size
            if self.lv:
                return f"_lv=({UT[sz]})({expr});"
            return f"Y0_ST({UT[sz]},{self.addr(op, insn)},{expr});"
        raise Unsupported("wr operand")

    def opsz(self, op):
        if op.type == X.X86_OP_REG:
            g = self.gpr(op.reg)
            if g:
                return 1 if g[1] == -1 else g[1]
        return op.size

    def xi(self, reg):
        return XMM[reg]

    def flv(self, f):
        return self.live_flags is None or f in self.live_flags

    def lmask(self):
        fl = [f for f in ("CF", "OF", "ZF", "SF", "PF", "AF") if self.flv(f)]
        return "|".join("Y0_" + f for f in fl) if fl else "0"

    def flags_logic(self, res, sz):
        if self.dead_flags:
            return ""
        return (f"c->rflags=(c->rflags&~({self.lmask()}));"
                f"{{uint64_t _y0f_r=({res})&{MASK[sz]};"
                + (f"if(!_y0f_r)c->rflags|=Y0_ZF;" if self.flv("ZF") else "")
                + (f"if(_y0f_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;" if self.flv("SF") else "")
                + (f"if(y0_pf(_y0f_r))c->rflags|=Y0_PF;" if self.flv("PF") else "")
                + "}c->fundef=Y0_AF;")

    def flags_add(self, a, b, sz, carry=None):
        if self.dead_flags:
            return ""
        c0 = "0" if carry is None else carry
        return (f"{{uint64_t _y0f_a=({a})&{MASK[sz]},_y0f_b=({b})&{MASK[sz]},_y0f_c={c0};"
                f"__uint128_t _y0f_w=(__uint128_t)_y0f_a+_y0f_b+_y0f_c;uint64_t _y0f_r=(uint64_t)_y0f_w&{MASK[sz]};"
                f"c->rflags&=~({self.lmask()});"
                + (f"if((_y0f_w>>{sz * 8})&1)c->rflags|=Y0_CF;" if self.flv("CF") else "")
                + (f"if(((_y0f_a^_y0f_r)&(_y0f_b^_y0f_r))>>{sz * 8 - 1}&1)c->rflags|=Y0_OF;" if self.flv("OF") else "")
                + (f"if(((_y0f_a^_y0f_b^_y0f_r)>>4)&1)c->rflags|=Y0_AF;" if self.flv("AF") else "")
                + (f"if(!_y0f_r)c->rflags|=Y0_ZF;" if self.flv("ZF") else "")
                + (f"if(_y0f_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;" if self.flv("SF") else "")
                + (f"if(y0_pf(_y0f_r))c->rflags|=Y0_PF;" if self.flv("PF") else "")
                + "}c->fundef=0;")

    def flags_sub(self, a, b, sz, borrow=None, cmp_only=False):
        if self.dead_flags:
            return ""
        c0 = "0" if borrow is None else borrow
        return (f"{{uint64_t _y0f_a=({a})&{MASK[sz]},_y0f_b=({b})&{MASK[sz]},_y0f_c={c0};"
                f"__uint128_t _y0f_w=(__uint128_t)_y0f_a-_y0f_b-_y0f_c;uint64_t _y0f_r=(uint64_t)_y0f_w&{MASK[sz]};"
                f"c->rflags&=~({self.lmask()});"
                + (f"if((_y0f_w>>{sz * 8})&1)c->rflags|=Y0_CF;" if self.flv("CF") else "")
                + (f"if(((_y0f_a^_y0f_b)&(_y0f_a^_y0f_r))>>{sz * 8 - 1}&1)c->rflags|=Y0_OF;" if self.flv("OF") else "")
                + (f"if(((_y0f_a^_y0f_b^_y0f_r)>>4)&1)c->rflags|=Y0_AF;" if self.flv("AF") else "")
                + (f"if(!_y0f_r)c->rflags|=Y0_ZF;" if self.flv("ZF") else "")
                + (f"if(_y0f_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;" if self.flv("SF") else "")
                + (f"if(y0_pf(_y0f_r))c->rflags|=Y0_PF;" if self.flv("PF") else "")
                + "}c->fundef=0;")

    def lift_insn(self, insn, local_labels):
        m = insn.mnemonic.split(" ")[-1]
        memops = [o for o in insn.operands if o.type == X.X86_OP_MEM]
        locked = 0xF0 in insn.prefix or (m == "xchg" and memops)
        bitstr = m in ("bt", "bts", "btr", "btc") and len(insn.operands) > 1 and insn.operands[1].type == X.X86_OP_REG
        if m == "xchg" and memops:
            mop = memops[0]
            rop = next(o for o in insn.operands if o.type == X.X86_OP_REG)
            sz = mop.size
            t = UT[sz]
            a = self.addr(mop, insn)
            return [f"{{uint64_t _la={a};{t} _nv=({t})({self.rd_reg(rop.reg)});{t} _ov;"
                    f"if(_la&{sz - 1}){{_ov=Y0_LD({t},_la);Y0_ST({t},_la,_nv);}}"
                    f"else _ov=__atomic_exchange_n(({t}*)_la,_nv,__ATOMIC_SEQ_CST);{self.wr_reg(rop.reg, '(uint64_t)_ov')}}}"]
        if not (locked and memops) or m in ("xadd", "cmpxchg", "cmpxchg16b", "cmpxchg8b") or bitstr:
            return self._lift_insn(insn, local_labels)
        mop = memops[0]
        sz = mop.size
        if sz not in UT:
            raise Unsupported(f"locked {m} size {sz}")
        t = UT[sz]
        a = self.addr(mop, insn)
        self.lv = True
        try:
            body = "".join(self._lift_insn(insn, local_labels))
        finally:
            self.lv = False
        if "return" in body or "goto" in body:
            raise Unsupported(f"locked {m} control flow")
        return [f"{{uint64_t _la={a};if(_la&{sz - 1}){{{t} _lv=Y0_LD({t},_la);{body}Y0_ST({t},_la,_lv);}}"
                f"else{{{t} _old=__atomic_load_n(({t}*)_la,__ATOMIC_SEQ_CST);for(;;){{{t} _lv=_old;{body}"
                f"if(__atomic_compare_exchange_n(({t}*)_la,&_old,_lv,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))break;}}}}}}"]

    def _lift_insn(self, insn, local_labels):
        m = insn.mnemonic
        for pre in ("rep ", "repe ", "repz ", "repne ", "repnz ", "lock "):
            if m.startswith(pre):
                m = m[len(pre):]
                break
        ops = insn.operands
        out = []
        emit = out.append

        def dst_store(expr, sz=None):
            emit(self.wr(ops[0], insn, expr, sz))

        if m in ("nop", "pause", "endbr64", "endbr32", "prefetchnta", "prefetcht0",
                 "prefetcht1", "prefetcht2", "prefetchw", "sfence", "lfence", "mfence",
                 "fwait", "wait"):
            return [";"]
        if m in ("fnclex", "fclex"):
            return ["*(uint16_t*)(c->x87+68)&=0x7f00;"]
        if m in ("fninit", "finit"):
            return ["Y0_FTOP(c)=0;*(uint16_t*)(c->x87+68)=0;Y0_FCW_(c)=0x37f^0x27f;"]
        if m == "fldcw":
            return [f"Y0_FCW_(c)=(uint16_t)(({self.rd(ops[0], insn, 2)})^0x27f);"]
        if m in ("fnstenv", "fstenv", "fldenv"):
            a = self.addr(ops[0], insn).replace("@P@", "")
            return [f"y0_xsave(c,{a},{9 if m == 'fldenv' else 8},0);"]
        if m in ("fnstcw", "fstcw"):
            return [self.wr(ops[0], insn, "Y0_FCW(c)", 2)]
        if m in X87_OPS:
            return self.x87(m, ops, insn)
        if m == "cld":
            return ["c->rflags&=~Y0_DF;"]
        if m == "std":
            return ["c->rflags|=Y0_DF;"]
        if m == "stc":
            return ["c->rflags|=Y0_CF;c->fundef&=~Y0_CF;"]
        if m == "clc":
            return ["c->rflags&=~Y0_CF;c->fundef&=~Y0_CF;"]
        if m == "cmc":
            return ["c->rflags^=Y0_CF;"]
        if m == "mov" or m == "movabs":
            sz = self.opsz(ops[0])
            if ops[1].type == X.X86_OP_REG and ops[1].reg in XMM:
                raise Unsupported("mov from xmm")
            if ops[0].type == X.X86_OP_REG and ops[0].reg in XMM:
                raise Unsupported("mov to xmm")
            dst_store(self.rd(ops[1], insn, sz), sz)
            return out
        if m == "lea":
            emit(self.wr(ops[0], insn, self.addr(ops[1], insn)))
            return out
        if m == "movzx":
            ssz = self.opsz(ops[1])
            dst_store(f"({UT[ssz]})({self.rd(ops[1], insn, ssz)})")
            return out
        if m in ("movsx", "movsxd"):
            ssz = self.opsz(ops[1])
            dsz = self.opsz(ops[0])
            dst_store(f"(uint{dsz * 8}_t)({ST[ssz]})({self.rd(ops[1], insn, ssz)})")
            return out
        if m in ("add", "sub", "and", "or", "xor", "cmp", "test", "adc", "sbb"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            b = self.rd(ops[1], insn, sz)
            if m == "add":
                emit(self.flags_add(a, b, sz))
                dst_store(f"({a})+({b})", sz)
            elif m == "adc":
                emit("{uint64_t _cin=(c->rflags&Y0_CF)?1:0;")
                emit(self.flags_add(a, b, sz, carry="_cin"))
                dst_store(f"({a})+({b})+_cin", sz)
                emit("}")
            elif m == "sub":
                emit(self.flags_sub(a, b, sz))
                dst_store(f"({a})-({b})", sz)
            elif m == "sbb":
                emit("{uint64_t _cin=(c->rflags&Y0_CF)?1:0;")
                emit(self.flags_sub(a, b, sz, borrow="_cin"))
                dst_store(f"({a})-({b})-_cin", sz)
                emit("}")
            elif m == "cmp":
                emit(self.flags_sub(a, b, sz))
            elif m == "test":
                emit(self.flags_logic(f"({a})&({b})", sz))
            else:
                op = {"and": "&", "or": "|", "xor": "^"}[m]
                emit(self.flags_logic(f"({a}){op}({b})", sz))
                dst_store(f"({a}){op}({b})", sz)
            return out
        if m in ("inc", "dec"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            emit(f"{{uint64_t _cf=c->rflags&Y0_CF;uint32_t _fu=c->fundef&Y0_CF;")
            emit(self.flags_add(a, "1", sz) if m == "inc" else self.flags_sub(a, "1", sz))
            emit("c->rflags=(c->rflags&~Y0_CF)|_cf;c->fundef=_fu;}")
            dst_store(f"({a}){'+' if m == 'inc' else '-'}1", sz)
            return out
        if m == "neg":
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            emit(self.flags_sub("0", a, sz))
            dst_store(f"-({a})", sz)
            return out
        if m == "not":
            sz = self.opsz(ops[0])
            dst_store(f"~({self.rd(ops[0], insn, sz)})", sz)
            return out
        if m in ("shl", "sal", "shr", "sar"):
            sz = self.opsz(ops[0])
            w = sz * 8
            a = f"(({self.rd(ops[0], insn, sz)})&{MASK[sz]})"
            cnt = self.rd(ops[1], insn) if len(ops) > 1 else "1"
            cmask = 63 if sz == 8 else 31
            if m in ("shl", "sal"):
                expr = f"(_n>={w}?0:(_a<<_n))"
                cf = f"(_n<={w}?((_a>>({w}-_n))&1):0)"
                of = f"(((_res>>{w - 1})&1)^(c->rflags&Y0_CF?1:0))"
            elif m == "shr":
                expr = f"(_n>={w}?0:(_a>>_n))"
                cf = f"(_n<={w}?((_a>>(_n-1))&1):0)"
                of = f"((_a>>{w - 1})&1)"
            else:
                expr = f"((uint64_t)(((int64_t)({ST[sz]})_a)>>(_n>={w}?{w - 1}:_n)))"
                cf = f"((((int64_t)({ST[sz]})_a)>>(_n>{w}?{w - 1}:_n-1))&1)"
                of = "0"
            emit(f"{{unsigned _n=({cnt})&{cmask};if(_n){{uint64_t _a={a};")
            emit(f"uint64_t _res=({expr})&{MASK[sz]};")
            emit(f"c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_PF|Y0_AF);")
            emit(f"if({cf})c->rflags|=Y0_CF;")
            emit(f"c->rflags&=~Y0_OF;if(_n==1&&{of})c->rflags|=Y0_OF;")
            emit(f"if(!_res)c->rflags|=Y0_ZF;if(_res>>{w - 1}&1)c->rflags|=Y0_SF;if(y0_pf(_res))c->rflags|=Y0_PF;")
            emit(f"c->fundef=Y0_AF|(_n!=1?Y0_OF:0)|(_n>={w}&&{1 if m != 'sar' else 0}?Y0_CF:0);")
            emit(self.wr(ops[0], insn, "_res", sz))
            emit("}" + (f"else{{{self.wr(ops[0], insn, self.rd(ops[0], insn, 4), 4)}}}" if sz == 4 and ops[0].type == X.X86_OP_REG else "") + "}")
            return out
        if m in ("rol", "ror"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            cnt = self.rd(ops[1], insn) if len(ops) > 1 else "1"
            w = sz * 8
            cmask = 63 if sz == 8 else 31
            if m == "rol":
                expr = f"(_n?((_v<<_n)|(_v>>({w}-_n))):_v)"
                cf = "(_res&1)"
                of = f"(((_res>>{w - 1})&1)^(_res&1))"
            else:
                expr = f"(_n?((_v>>_n)|(_v<<({w}-_n))):_v)"
                cf = f"((_res>>{w - 1})&1)"
                of = f"(((_res>>{w - 1})^(_res>>{w - 2}))&1)"
            emit(f"{{unsigned _m=({cnt})&{cmask};if(_m){{unsigned _n=_m%{w};uint64_t _v=({a})&{MASK[sz]};uint64_t _res={expr}&{MASK[sz]};")
            emit(self.wr(ops[0], insn, "_res", sz))
            emit(f"c->rflags&=~(Y0_CF|Y0_OF);if({cf})c->rflags|=Y0_CF;if(_m==1&&{of})c->rflags|=Y0_OF;")
            emit(f"c->fundef=(c->fundef&~(Y0_CF|Y0_OF))|(_m!=1?Y0_OF:0);")
            emit("}" + (f"else{{{self.wr(ops[0], insn, self.rd(ops[0], insn, 4), 4)}}}" if sz == 4 and ops[0].type == X.X86_OP_REG else "") + "}")
            return out
        if m in ("imul", "mul"):
            sz = self.opsz(ops[0])
            w = sz * 8
            FL = "c->rflags&=~(Y0_CF|Y0_OF);if(_ov)c->rflags|=(Y0_CF|Y0_OF);c->fundef=Y0_SF|Y0_ZF|Y0_AF|Y0_PF;"
            if len(ops) == 1:
                b = self.rd(ops[0], insn, sz)
                if m == "imul":
                    emit(f"{{__int128 _p=(__int128)({ST[sz]})(c->rax&{MASK[sz]})*(__int128)({ST[sz]})({b});")
                    emit(f"int _ov=(_p!=(__int128)({ST[sz]})_p);")
                else:
                    emit(f"{{__uint128_t _p=(__uint128_t)(c->rax&{MASK[sz]})*(__uint128_t)(({b})&{MASK[sz]});")
                    emit(f"int _ov=((_p>>{w})!=0);")
                if sz == 1:
                    emit("c->rax=(c->rax&~0xffffULL)|((uint64_t)_p&0xffff);")
                else:
                    emit(self.wr_reg({2: X.X86_REG_AX, 4: X.X86_REG_EAX, 8: X.X86_REG_RAX}[sz], "(uint64_t)_p"))
                    emit(self.wr_reg({2: X.X86_REG_DX, 4: X.X86_REG_EDX, 8: X.X86_REG_RDX}[sz], f"(uint64_t)(_p>>{w})"))
                emit(FL + "}")
                return out
            a = f"({ST[sz]})({self.rd(ops[-2], insn, sz)})"
            b = f"({ST[sz]})({self.rd(ops[-1], insn, sz)})"
            emit(f"{{__int128 _p=(__int128)({a})*(__int128)({b});int _ov=(_p!=(__int128)({ST[sz]})_p);")
            emit(self.wr(ops[0], insn, "(uint64_t)_p", sz))
            emit(FL + "}")
            return out
        if m in ("shld", "shrd"):
            sz = self.opsz(ops[0])
            w = sz * 8
            d = f"((__uint128_t)(({self.rd(ops[0], insn, sz)})&{MASK[sz]}))"
            sr = f"((__uint128_t)(({self.rd(ops[1], insn, sz)})&{MASK[sz]}))"
            cnt = self.rd(ops[2], insn)
            if m == "shld":
                emit(f"{{unsigned _n=({cnt})&{63 if sz == 8 else 31};if(_n){{__uint128_t _c=({d}<<{w})|{sr};uint64_t _d=(uint64_t)({d});")
                emit(f"uint64_t _res=(uint64_t)((_c<<_n)>>{w})&{MASK[sz]};uint64_t _cf=(uint64_t)(_c>>({2 * w}-_n))&1;")
            else:
                emit(f"{{unsigned _n=({cnt})&{63 if sz == 8 else 31};if(_n){{__uint128_t _c=({sr}<<{w})|{d};uint64_t _d=(uint64_t)({d});")
                emit(f"uint64_t _res=(uint64_t)(_c>>_n)&{MASK[sz]};uint64_t _cf=(uint64_t)(_c>>(_n-1))&1;")
            emit("c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_PF|Y0_AF|Y0_OF);if(_cf)c->rflags|=Y0_CF;")
            emit(f"if(_n==1&&((_res^_d)>>{w - 1}&1))c->rflags|=Y0_OF;")
            emit(f"if(!_res)c->rflags|=Y0_ZF;if(_res>>{w - 1}&1)c->rflags|=Y0_SF;if(y0_pf(_res))c->rflags|=Y0_PF;")
            emit("c->fundef=Y0_AF|(_n!=1?Y0_OF:0);")
            emit(self.wr(ops[0], insn, "_res", sz))
            emit("}" + (f"else{{{self.wr(ops[0], insn, self.rd(ops[0], insn, 4), 4)}}}" if sz == 4 and ops[0].type == X.X86_OP_REG else "") + "}")
            return out
        if m in ("rcl", "rcr"):
            sz = self.opsz(ops[0])
            w = sz * 8
            cnt = self.rd(ops[1], insn) if len(ops) > 1 else "1"
            cmask = 63 if sz == 8 else 31
            mod = {1: 9, 2: 17, 4: 32, 8: 64}[sz]
            emit(f"{{unsigned _m=({cnt})&{cmask};unsigned _t=_m%{mod};uint64_t _v=({self.rd(ops[0], insn, sz)})&{MASK[sz]};uint64_t _cf=(c->rflags&Y0_CF)?1:0;")
            if m == "rcr":
                emit(f"uint64_t _of=((_v>>{w - 1})&1)^_cf;")
                emit(f"for(unsigned _i=0;_i<_t;_i++){{uint64_t _nc=_v&1;_v=(_v>>1)|(_cf<<{w - 1});_cf=_nc;}}")
            else:
                emit(f"for(unsigned _i=0;_i<_t;_i++){{uint64_t _nc=(_v>>{w - 1})&1;_v=((_v<<1)|_cf)&{MASK[sz]};_cf=_nc;}}")
                emit(f"uint64_t _of=((_v>>{w - 1})&1)^_cf;")
            emit("if(_m){")
            emit(self.wr(ops[0], insn, "_v", sz))
            emit("c->rflags=(c->rflags&~(Y0_CF|Y0_OF))|(_cf?Y0_CF:0)|((_m==1&&_of)?Y0_OF:0);")
            emit("c->fundef=(c->fundef&~(Y0_CF|Y0_OF))|(_m!=1?Y0_OF:0);}")
            if sz == 4 and ops[0].type == X.X86_OP_REG:
                emit("else{" + self.wr(ops[0], insn, self.rd(ops[0], insn, 4), 4) + "}")
            emit("}")
            return out
        if m == "enter":
            if ops[1].imm != 0:
                raise Unsupported("enter nesting level")
            return [f"c->rsp-=8;Y0_ST(uint64_t,c->rsp,c->rbp);c->rbp=c->rsp;c->rsp-={ops[0].imm};"]
        if m in ("div", "idiv"):
            sz = self.opsz(ops[0])
            d = self.rd(ops[0], insn, sz)
            if sz == 1:
                dz = f"{{y0_fault(c,0x{insn.address:x}ULL,0xC0000094u);return;}}"
                de = f"{{y0_fault(c,0x{insn.address:x}ULL,0xC0000095u);return;}}"
                if m == "div":
                    emit(f"{{uint32_t _n=(uint32_t)(c->rax&0xffff),_d=(uint32_t)(({d})&0xff);if(!_d){dz}uint32_t _q=_n/_d;if(_q>0xff){de}")
                    emit("c->rax=(c->rax&~0xffffULL)|((uint64_t)(_n%_d)<<8)|_q;")
                else:
                    emit(f"{{int32_t _n=(int16_t)(c->rax&0xffff),_d=(int8_t)(({d})&0xff);if(!_d){dz}int32_t _q=_n/_d;if(_q<-128||_q>127){de}")
                    emit("c->rax=(c->rax&~0xffffULL)|((uint64_t)(uint8_t)(_n%_d)<<8)|(uint8_t)_q;")
                emit("c->fundef=Y0_CF|Y0_OF|Y0_SF|Y0_ZF|Y0_AF|Y0_PF;}")
                return out
            w = sz * 8
            lo = {2: "(c->rax&0xffff)", 4: "(c->rax&0xffffffff)", 8: "c->rax"}[sz]
            hi = {2: "(c->rdx&0xffff)", 4: "(c->rdx&0xffffffff)", 8: "c->rdx"}[sz]
            dz = f"{{y0_fault(c,0x{insn.address:x}ULL,0xC0000094u);return;}}"
            de = f"{{y0_fault(c,0x{insn.address:x}ULL,0xC0000095u);return;}}"
            uraw = f"((((__uint128_t){hi})<<{w})|(__uint128_t){lo})"
            if m == "div":
                emit(f"{{__uint128_t _n={uraw};uint64_t _d=({d})&{MASK[sz]};if(!_d){dz}")
                emit(f"__uint128_t _qq=_n/_d;if(_qq>>{w}){de}uint64_t _q=(uint64_t)_qq,_r=(uint64_t)(_n%_d);")
            else:
                sn = {2: "(__int128)(int32_t)(uint32_t)", 4: "(__int128)(int64_t)(uint64_t)", 8: "(__int128)"}[sz]
                emit(f"{{__int128 _n={sn}{uraw};__int128 _d=({ST[sz]})({d});if(!_d){dz}")
                if sz == 8:
                    emit(f"if(_d==-1&&_n==(__int128)((__uint128_t)1<<127)){de}")
                emit(f"__int128 _qq=_n/_d;if(_qq!=(__int128)({ST[sz]})_qq){de}uint64_t _q=(uint64_t)_qq,_r=(uint64_t)(_n%_d);")
            emit(self.wr_reg({2: X.X86_REG_AX, 4: X.X86_REG_EAX, 8: X.X86_REG_RAX}[sz], "_q"))
            emit(self.wr_reg({2: X.X86_REG_DX, 4: X.X86_REG_EDX, 8: X.X86_REG_RDX}[sz], "_r"))
            emit("c->fundef=Y0_CF|Y0_OF|Y0_SF|Y0_ZF|Y0_AF|Y0_PF;}")
            return out
        if m in ("cwde", "cdqe", "cbw"):
            if m == "cbw":
                emit(self.wr_reg(X.X86_REG_AX, "(uint16_t)(int16_t)(int8_t)(c->rax&0xff)"))
            elif m == "cwde":
                emit(self.wr_reg(X.X86_REG_EAX, "(uint32_t)(int32_t)(int16_t)(c->rax&0xffff)"))
            else:
                emit("c->rax=(uint64_t)(int64_t)(int32_t)(c->rax&0xffffffff);")
            return out
        if m in ("cdq", "cqo", "cwd"):
            if m == "cwd":
                emit(self.wr_reg(X.X86_REG_DX, "((c->rax&0x8000)?0xffff:0)"))
            elif m == "cdq":
                emit(self.wr_reg(X.X86_REG_EDX, "((c->rax&0x80000000ULL)?0xffffffffULL:0)"))
            else:
                emit("c->rdx=((c->rax>>63)?~0ULL:0);")
            return out
        if m.startswith("set"):
            cc = m[3:]
            if cc in CC:
                emit(f"{{uint64_t F=c->rflags;")
                emit(self.wr(ops[0], insn, f"({CC[cc]}?1:0)", 1))
                emit("}")
                return out
        if m.startswith("cmov"):
            cc = m[4:]
            if cc in CC:
                sz = self.opsz(ops[0])
                emit(f"{{uint64_t F=c->rflags;if({CC[cc]}){{")
                emit(self.wr(ops[0], insn, self.rd(ops[1], insn, sz), sz))
                emit("}")
                if sz == 4:
                    emit(f"else{{{self.wr(ops[0], insn, self.rd(ops[0], insn, sz), sz)}}}")
                emit("}")
                return out
        if m in ("push",):
            sz = self.opsz(ops[0])
            sz = 8
            emit(f"{{uint64_t _pv={self.rd(ops[0], insn, 8)};c->rsp-=8;Y0_ST(uint64_t,c->rsp,_pv);}}")
            return out
        if m in ("pop",):
            emit(f"{{uint64_t _v=Y0_LD(uint64_t,c->rsp);c->rsp+=8;")
            emit(self.wr(ops[0], insn, "_v", 8))
            emit("}")
            return out
        if m == "xchg":
            sz = self.opsz(ops[0])
            emit(f"{{uint64_t _t=({self.rd(ops[0], insn, sz)});")
            emit(self.wr(ops[0], insn, self.rd(ops[1], insn, sz), sz))
            emit(self.wr(ops[1], insn, "_t", sz))
            emit("}")
            return out
        if m == "stmxcsr":
            return [f"Y0_ST(uint32_t,{self.addr(ops[0], insn)},c->mxcsr);"]
        if m == "ldmxcsr":
            return [f"c->mxcsr=Y0_LD(uint32_t,{self.addr(ops[0], insn)});y0_set_mxcsr(c);"]
        if m == "cpuid":
            return ["y0_cpuid(c);"]
        if m == "int" and ops and ops[0].type == X.X86_OP_IMM:
            n = ops[0].imm & 0xff
            if n == 0x29:
                return [f"y0_fastfail(c,0x{insn.address:x}ULL);"]
            code = {0x2c: "0xC0000420u", 0x2d: "0x80000003u", 3: "0x80000003u", 4: "0xC0000095u"}.get(n, "0xC0000005u")
            return [f"y0_fault(c,0x{insn.address:x}ULL,{code});return;"]
        if m == "int3":
            return [f"y0_fault(c,0x{insn.address:x}ULL,0x80000003u);return;"]
        if m == "rdtsc":
            return ["{uint64_t _t=y0_rdtsc(c);c->rax=(uint32_t)_t;c->rdx=(uint32_t)(_t>>32);}"]
        if m == "xgetbv":
            return ["c->rax=7;c->rdx=0;"]
        if m.rstrip("4").rstrip("6") in ("fxsave", "fxrstor", "xsave", "xsaveopt", "xsavec", "xsaves", "xrstor", "xrstors"):
            k = m.rstrip("4").rstrip("6")
            kind = (1 if "rstor" in k else 0) | (0 if k.startswith("fx") else 2) | (4 if k in ("xsavec", "xsaves") else 0)
            a = self.addr(ops[0], insn).replace("@P@", "")
            return [f"y0_xsave(c,{a},{kind},((c->rdx<<32)|(uint32_t)c->rax));"]
        if m == "pushfq":
            return ["c->rsp-=8;Y0_ST(uint64_t,c->rsp,c->rflags);"]
        if m == "popfq":
            return ["{uint64_t _v=Y0_LD(uint64_t,c->rsp);c->rsp+=8;c->rflags=(_v&0x244cd5ULL)|(c->rflags&~0x244cd5ULL)|2;c->fundef=0;}"]
        if m == "xlatb":
            return ["c->rax=(c->rax&~0xffULL)|Y0_LD(uint8_t,c->rbx+(c->rax&0xff));"]
        if m == "lahf":
            return ["c->rax=(c->rax&~0xff00ULL)|((uint64_t)((c->rflags&0xd5)|2)<<8);"]
        if m == "sahf":
            return ["c->rflags=(c->rflags&~0xd5ULL)|((c->rax>>8)&0xd5);c->fundef&=~(Y0_CF|Y0_PF|Y0_AF|Y0_ZF|Y0_SF);"]
        if m in ("cmpxchg16b", "cmpxchg8b"):
            a = self.addr(ops[0], insn)
            if m == "cmpxchg16b":
                emit(f"{{unsigned __int128 xe_=((unsigned __int128)c->rdx<<64)|c->rax;unsigned __int128 xn_=((unsigned __int128)c->rcx<<64)|c->rbx;"
                     f"int xok_=__atomic_compare_exchange_n((unsigned __int128*){a},&xe_,xn_,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);"
                     f"if(!xok_){{c->rax=(uint64_t)xe_;c->rdx=(uint64_t)(xe_>>64);}}")
            else:
                emit(f"{{uint64_t xe_=((uint64_t)(uint32_t)c->rdx<<32)|(uint32_t)c->rax;uint64_t xn_=((uint64_t)(uint32_t)c->rcx<<32)|(uint32_t)c->rbx;"
                     f"int xok_=__atomic_compare_exchange_n((uint64_t*){a},&xe_,xn_,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);"
                     f"if(!xok_){{c->rax=(uint32_t)xe_;c->rdx=(uint32_t)(xe_>>32);}}")
            emit("c->rflags=(c->rflags&~Y0_ZF)|(xok_?Y0_ZF:0);c->fundef&=~Y0_ZF;}")
            return out
        if m in ("xadd", "cmpxchg"):
            sz = self.opsz(ops[0])
            ut = UT[sz]
            mk = MASK[sz]
            src = self.rd(ops[1], insn, sz)
            if m == "xadd":
                if ops[0].type == X.X86_OP_MEM:
                    emit(f"{{uint64_t xs_=({src})&{mk};uint64_t xo_=__atomic_fetch_add(({ut}*){self.addr(ops[0], insn)},({ut})xs_,__ATOMIC_SEQ_CST);")
                else:
                    emit(f"{{uint64_t xs_=({src})&{mk};uint64_t xo_=({self.rd(ops[0], insn, sz)})&{mk};")
                    emit(self.wr(ops[0], insn, "xo_+xs_", sz))
                emit(self.flags_add("xo_", "xs_", sz))
                emit(self.wr(ops[1], insn, "xo_", sz))
                emit("}")
                return out
            acc_rd = "c->rax" if sz == 8 else f"(c->rax&{mk})"
            if sz == 8:
                acc_wr = "c->rax=xo_;"
            elif sz == 4:
                acc_wr = "c->rax=(uint32_t)xo_;"
            else:
                acc_wr = f"c->rax=(c->rax&~{mk})|(xo_&{mk});"
            if ops[0].type == X.X86_OP_MEM:
                emit(f"{{uint64_t xa_={acc_rd};{ut} xe_=({ut})xa_;int xok_=__atomic_compare_exchange_n(({ut}*){self.addr(ops[0], insn)},&xe_,({ut})(({src})&{mk}),0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);uint64_t xo_=(uint64_t)xe_;")
            else:
                emit(f"{{uint64_t xa_={acc_rd};uint64_t xo_=({self.rd(ops[0], insn, sz)})&{mk};int xok_=xa_==xo_;if(xok_){{")
                emit(self.wr(ops[0], insn, f"({src})&{mk}", sz))
                emit("}")
            emit(self.flags_sub("xa_", "xo_", sz))
            wb = self.wr(ops[0], insn, "xo_", sz) if ops[0].type == X.X86_OP_REG else ""
            emit(f"if(!xok_){{{wb}{acc_wr}}}")
            emit("}")
            return out
        if m in ("bt", "btr", "bts", "btc") and ops[0].type == X.X86_OP_MEM and ops[1].type == X.X86_OP_REG:
            sz = self.opsz(ops[0])
            w = sz * 8
            t = UT[sz]
            lg = {2: 4, 4: 5, 8: 6}[sz]
            emit(f"{{int64_t _bo=(int64_t)({ST[sz]})({self.rd_reg(ops[1].reg)});uint64_t _ea={self.addr(ops[0], insn)}+(uint64_t)((_bo>>{lg})*{sz});unsigned _bi=(unsigned)(_bo&{w - 1});")
            cf = "c->rflags=(c->rflags&~Y0_CF)|(((_v>>_bi)&1)?Y0_CF:0);c->fundef=(c->fundef&Y0_ZF)|Y0_OF|Y0_SF|Y0_AF|Y0_PF;"
            if m == "bt":
                emit(f"uint64_t _v=Y0_LD({t},_ea);{cf}}}")
                return out
            op = {"btr": "&~", "bts": "|", "btc": "^"}[m]
            if 0xF0 in insn.prefix:
                emit(f"if(_ea&{sz - 1}){{uint64_t _v=Y0_LD({t},_ea);{cf}Y0_ST({t},_ea,({t})(_v {op}(1ULL<<_bi)));}}"
                     f"else{{{t} _o=__atomic_load_n(({t}*)_ea,__ATOMIC_SEQ_CST);for(;;){{uint64_t _v=_o;{cf}"
                     f"if(__atomic_compare_exchange_n(({t}*)_ea,&_o,({t})(_v {op}(1ULL<<_bi)),0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))break;}}}}}}")
            else:
                emit(f"uint64_t _v=Y0_LD({t},_ea);{cf}Y0_ST({t},_ea,({t})(_v {op}(1ULL<<_bi)));}}")
            return out
        if m in ("bt", "btr", "bts", "btc"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            b = self.rd(ops[1], insn)
            emit(f"{{unsigned _bi=({b})&{sz * 8 - 1};uint64_t _v=({a});")
            emit(f"c->rflags=(c->rflags&~Y0_CF)|(((_v>>_bi)&1)?Y0_CF:0);c->fundef=(c->fundef&Y0_ZF)|Y0_OF|Y0_SF|Y0_AF|Y0_PF;")
            if m != "bt":
                op = {"btr": "&~", "bts": "|", "btc": "^"}[m]
                emit(self.wr(ops[0], insn, f"_v {op}(1ULL<<_bi)", sz))
            emit("}")
            return out
        if m == "bswap":
            sz = self.opsz(ops[0])
            fn = {4: "__builtin_bswap32", 8: "__builtin_bswap64"}[sz]
            dst_store(f"{fn}({self.rd(ops[0], insn, sz)})", sz)
            return out
        if m in ("ret", "retn"):
            imm = ops[0].imm if ops else 0
            emit(f"c->rsp+={8 + imm};return;")
            return out
        if m == "leave":
            emit("c->rsp=c->rbp;{uint64_t _v=Y0_LD(uint64_t,c->rsp);c->rsp+=8;c->rbp=_v;}")
            return out
        try:
            return self.lift_sse(insn, local_labels)
        except (KeyError, IndexError, AttributeError) as ex:
            raise Unsupported(f"{m} operand form")

    def shim(self, insn, m, ops):
        txt = "".join(self.lift_sse(_Insn(insn, m, ops), None))
        for k in range(len(TMPX)):
            txt = txt.replace(f"c->xmm[{16 + k}]", f"_t{k}")
        return txt

    def lift_mmx(self, insn):
        m = insn.mnemonic
        ops = insn.operands

        def ismm(o):
            return o.type == X.X86_OP_REG and o.reg in MMX

        def mm(o):
            return f"c->mm[{MMX[o.reg]}]"

        def q(o, w=8):
            return mm(o) if ismm(o) else f"Y0_LD(uint{w * 8}_t,{self.addr(o, insn)})"

        if m in ("emms", "femms"):
            return [";"]
        if m in ("movd", "movq"):
            d, s = ops
            w = 4 if m == "movd" else 8
            if ismm(d):
                v = self.rd_reg(s.reg) if s.type == X.X86_OP_REG and not ismm(s) else q(s, w)
                return [f"{mm(d)}=(uint{w * 8}_t)({v});"]
            if d.type == X.X86_OP_REG:
                return [self.wr_reg(d.reg, f"(uint{w * 8}_t){mm(s)}")]
            return [f"Y0_ST(uint{w * 8}_t,{self.addr(d, insn)},(uint{w * 8}_t){mm(s)});"]
        if m == "movntq":
            return [f"Y0_ST(uint64_t,{self.addr(ops[0], insn)},{mm(ops[1])});"]
        if m == "movq2dq":
            x = XMM[ops[0].reg]
            return [f"c->xmm[{x}].q[0]={mm(ops[1])};c->xmm[{x}].q[1]=0;"]
        if m == "movdq2q":
            return [f"{mm(ops[0])}=c->xmm[{XMM[ops[1].reg]}].q[0];"]
        if m == "maskmovq":
            return [f"{{uint64_t _v={mm(ops[0])},_k={mm(ops[1])};for(int _i=0;_i<8;_i++)if((_k>>(8*_i+7))&1)Y0_ST(uint8_t,c->rdi+_i,(uint8_t)(_v>>(8*_i)));}}"]
        if m == "pshufb":
            return [f"{{uint64_t _a={mm(ops[0])},_b={q(ops[1])},_r=0;for(int _i=0;_i<8;_i++)if(!((_b>>(8*_i+7))&1))_r|=((_a>>(8*((_b>>(8*_i))&7)))&0xff)<<(8*_i);{mm(ops[0])}=_r;}}"]
        if m == "palignr":
            imm = ops[2].imm
            v = "0" if imm >= 16 else f"(uint64_t)((((__uint128_t){mm(ops[0])}<<64)|{q(ops[1])})>>{imm * 8})"
            return [f"{mm(ops[0])}={v};"]
        if m in MMX_PAIR:
            return [f"{{y0_xmm _t0={{.q={{{mm(ops[0])},{q(ops[1])}}}}};{self.shim(insn, m, [_Op(X.X86_OP_REG, TMPX[0]), _Op(X.X86_OP_REG, TMPX[0])])}{mm(ops[0])}=_t0.q[0];}}"]
        if m in MMX_HI or m in MMX_LANE:
            base = {"pshufw": "pshuflw"}.get(m, m)
            sh = ""
            if m in MMX_HI:
                base = m.replace("punpckh", "punpckl")
                sh = ">>32"
            w = 4 if m in ("punpcklbw", "punpcklwd", "punpckldq") else 8
            decl, fops = [], []
            for o in ops:
                if ismm(o) or (o.type == X.X86_OP_MEM and m != "pinsrw"):
                    k = len(decl)
                    decl.append(f"_t{k}={{.q={{({q(o, w)}){sh},0}}}}")
                    fops.append(_Op(X.X86_OP_REG, TMPX[k]))
                elif o.type == X.X86_OP_IMM and m in ("pinsrw", "pextrw"):
                    fops.append(_Op(X.X86_OP_IMM, imm=o.imm & 3, size=1))
                else:
                    fops.append(o)
            wb = f"{mm(ops[0])}=_t0.q[0];" if ismm(ops[0]) else ""
            return [f"{{y0_xmm {','.join(decl)};{self.shim(insn, base, fops)}{wb}}}"]
        raise Unsupported(m)

    def lift_bmi(self, insn):
        m = insn.mnemonic
        ops = insn.operands
        sz = self.opsz(ops[0])
        w = sz * 8
        mk = MASK[sz]
        if m == "mulx":
            hi, lo = ops[0], ops[1]
            return [f"{{__uint128_t _p=(__uint128_t)(c->rdx&{mk})*(__uint128_t)(({self.rd(ops[2], insn, sz)})&{mk});"
                    f"{self.wr(lo, insn, '(uint64_t)_p', sz)}{self.wr(hi, insn, f'(uint64_t)(_p>>{w})', sz)}}}"]
        if m in ("shlx", "shrx", "sarx"):
            a = f"(({self.rd(ops[1], insn, sz)})&{mk})"
            n = f"(({self.rd(ops[2], insn, sz)})&{w - 1})"
            e = {"shlx": f"{a}<<{n}", "shrx": f"{a}>>{n}", "sarx": f"(uint64_t)(({ST[sz]}){a}>>{n})"}[m]
            return [self.wr(ops[0], insn, e, sz)]
        if m == "rorx":
            n = ops[2].imm & (w - 1)
            a = f"(({self.rd(ops[1], insn, sz)})&{mk})"
            return [self.wr(ops[0], insn, f"{a}>>{n}|{a}<<{(w - n) & (w - 1)}" if n else a, sz)]
        fz = "if(!_r)c->rflags|=Y0_ZF;"
        fs = f"if(_r>>{w - 1}&1)c->rflags|=Y0_SF;"
        clr = "c->rflags&=~(Y0_CF|Y0_OF|Y0_ZF|Y0_SF|Y0_AF|Y0_PF);c->fundef=Y0_AF|Y0_PF;"
        if m in ("blsr", "blsi", "blsmsk"):
            e, cf, zf = {"blsr": ("_s&(_s-1)", "!_s", fz), "blsi": ("_s&(0-_s)", "_s", fz), "blsmsk": ("_s^(_s-1)", "!_s", "")}[m]
            return [f"{{uint64_t _s=({self.rd(ops[1], insn, sz)})&{mk};uint64_t _r=({e})&{mk};{clr}if({cf})c->rflags|=Y0_CF;{zf}{fs}{self.wr(ops[0], insn, '_r', sz)}}}"]
        if m == "bextr":
            return [f"{{uint64_t _s=({self.rd(ops[1], insn, sz)})&{mk},_k=({self.rd(ops[2], insn, sz)});unsigned _st=_k&0xff,_ln=(_k>>8)&0xff;"
                    f"uint64_t _r=_st>{w - 1}?0:_s>>_st;if(_ln<64)_r&=(1ULL<<_ln)-1;{clr}{fz}{self.wr(ops[0], insn, '_r', sz)}}}"]
        if m in ("pdep", "pext"):
            body = ("for(uint64_t _b=1;_k;_b<<=1){uint64_t _l=_k&(0-_k);if(_s&_b)_r|=_l;_k&=_k-1;}" if m == "pdep"
                    else "for(uint64_t _b=1;_k;_b<<=1){uint64_t _l=_k&(0-_k);if(_s&_l)_r|=_b;_k&=_k-1;}")
            return [f"{{uint64_t _s=({self.rd(ops[1], insn, sz)})&{mk},_k=({self.rd(ops[2], insn, sz)})&{mk},_r=0;{body}{self.wr(ops[0], insn, '_r', sz)}}}"]
        if m in ("adcx", "adox"):
            fl = "Y0_CF" if m == "adcx" else "Y0_OF"
            return [f"{{uint64_t _a=({self.rd(ops[0], insn, sz)})&{mk},_b=({self.rd(ops[1], insn, sz)})&{mk},_i=!!(c->rflags&{fl});"
                    f"__uint128_t _t=(__uint128_t)_a+_b+_i;uint64_t _r=(uint64_t)_t&{mk};c->rflags&=~{fl};if((_t>>{w})&1)c->rflags|={fl};{self.wr(ops[0], insn, '_r', sz)}}}"]
        if m == "movbe":
            bs = {2: "__builtin_bswap16", 4: "__builtin_bswap32", 8: "__builtin_bswap64"}
            if ops[0].type == X.X86_OP_MEM:
                n = self.opsz(ops[1])
                return [self.wr(ops[0], insn, f"{bs[n]}(({self.rd(ops[1], insn, n)})&{MASK[n]})", n)]
            return [self.wr(ops[0], insn, f"{bs[sz]}(({self.rd(ops[1], insn, sz)})&{mk})", sz)]
        if m == "crc32":
            n = self.opsz(ops[1])
            fn = {1: "__builtin_arm_crc32cb", 2: "__builtin_arm_crc32ch", 4: "__builtin_arm_crc32cw", 8: "__builtin_arm_crc32cd"}[n]
            return [self.wr(ops[0], insn, f"(uint64_t){fn}((uint32_t)({self.rd(ops[0], insn, sz)}),({self.rd(ops[1], insn, n)}))", sz)]
        if m == "andn":
            r = f"(~({self.rd(ops[1], insn, sz)})&({self.rd(ops[2], insn, sz)}))"
            fl = self.flags_logic(r, sz)
            return [f"{{uint64_t _r={r};{fl}{'c->fundef=Y0_AF|Y0_PF;' if fl else ''}{self.wr(ops[0], insn, '_r', sz)}}}"]
        src = self.rd(ops[1], insn, sz)
        idx = self.rd(ops[2], insn, sz)
        return [f"{{unsigned _n=({idx})&0xff;uint64_t _s=({src})&{mk};uint64_t _r=_n<{w}?_s&((1ULL<<_n)-1):_s;"
                f"c->rflags&=~(Y0_CF|Y0_OF|Y0_ZF|Y0_SF);if(_n>{w - 1})c->rflags|=Y0_CF;if(!_r)c->rflags|=Y0_ZF;if(_r>>{w - 1}&1)c->rflags|=Y0_SF;"
                f"c->fundef=Y0_AF|Y0_PF;{self.wr(ops[0], insn, '_r', sz)}}}"]

    def lift_vex(self, insn):
        ops = insn.operands
        if any((o.type == X.X86_OP_REG and o.reg in YMM) or (o.type == X.X86_OP_MEM and o.size == 32) for o in ops) or insn.mnemonic.startswith(("vgather", "vpgather")) or insn.mnemonic in ("vcvtph2ps", "vcvtps2ph"):
            return self.lift_ymm(insn)
        out = self.lift_vex128(insn)
        m = insn.mnemonic
        if not getattr(self, "_in_ymm", False) and ops and ops[0].type == X.X86_OP_REG and ops[0].reg in XMM and XMM[ops[0].reg] < 16 and m not in VEX_NO_XDEST:
            out = out + [f"memset(&c->ymmh[{XMM[ops[0].reg]}],0,16);"]
        return out

    def lift_ymm(self, insn):
        m = insn.mnemonic
        ops = insn.operands
        out = []
        emit = out.append
        R = X.X86_OP_REG

        def isy(o):
            return o.type == R and o.reg in YMM

        def lo(o):
            return f"c->xmm[{YMM[o.reg]}]" if isy(o) else f"c->xmm[{XMM[o.reg]}]"

        def hi(o):
            return f"c->ymmh[{YMM[o.reg]}]"

        def addr(o, off=0):
            a = self.addr(_Op(X.X86_OP_MEM, mem=_MemOff(o.mem, off), size=16), insn)
            return a

        def lo_src(o):
            return lo(o) if o.type == R else f"Y0_LD(y0_xmm,{addr(o)})"

        def hi_src(o):
            return hi(o) if isy(o) else f"Y0_LD(y0_xmm,{addr(o, 16)})"

        def ld_n(o, n):
            if o.type == R:
                return lo(o)
            if n == 16:
                return f"Y0_LD(y0_xmm,{addr(o)})"
            u = {8: "q", 4: "d", 2: "w"}[n]
            return f"((y0_xmm){{.{u}={{Y0_LD(uint{n * 8}_t,{addr(o)})}}}})"

        def put_x(o, v):
            if o.type == R:
                i = YMM[o.reg] if isy(o) else XMM[o.reg]
                emit(f"c->xmm[{i}]={v};memset(&c->ymmh[{i}],0,16);")
            else:
                emit(f"Y0_ST(y0_xmm,{addr(o)},{v});")

        if m == "vzeroupper":
            return ["memset(c->ymmh,0,sizeof(c->ymmh));"]
        if m == "vzeroall":
            return ["memset(c->xmm,0,sizeof(c->xmm));memset(c->ymmh,0,sizeof(c->ymmh));"]
        if m in ("vbroadcastss", "vbroadcastsd") or m.startswith("vpbroadcast"):
            u, w = {"vbroadcastss": ("d", 4), "vbroadcastsd": ("q", 8), "vpbroadcastb": ("b", 1), "vpbroadcastw": ("w", 2), "vpbroadcastd": ("d", 4), "vpbroadcastq": ("q", 8)}[m]
            v = f"{lo(ops[1])}.{u}[0]" if ops[1].type == R else f"Y0_LD(uint{w * 8}_t,{addr(ops[1])})"
            emit(f"{{uint{w * 8}_t _v={v};for(int _i=0;_i<{16 // w};_i++){{{lo(ops[0])}.{u}[_i]=_v;{hi(ops[0])}.{u}[_i]=_v;}}}}")
            return out
        if m in ("vbroadcastf128", "vbroadcasti128"):
            emit(f"{{y0_xmm _v=Y0_LD(y0_xmm,{addr(ops[1])});{lo(ops[0])}=_v;{hi(ops[0])}=_v;}}")
            return out
        if m in ("vinsertf128", "vinserti128"):
            imm = ops[3].imm & 1
            emit(f"{{y0_xmm _a={lo(ops[1])},_b={hi(ops[1])},_s={lo_src(ops[2])};{lo(ops[0])}={'_a' if imm else '_s'};{hi(ops[0])}={'_s' if imm else '_b'};}}")
            return out
        if m in ("vextractf128", "vextracti128"):
            v = hi(ops[1]) if ops[2].imm & 1 else lo(ops[1])
            put_x(ops[0], v)
            return out
        if m in ("vperm2f128", "vperm2i128"):
            imm = ops[3].imm
            emit(f"{{y0_xmm _q[4]={{{lo(ops[1])},{hi(ops[1])},{lo_src(ops[2])},{hi_src(ops[2])}}},_z={{0}};"
                 f"{lo(ops[0])}={'_z' if imm & 8 else f'_q[{imm & 3}]'};{hi(ops[0])}={'_z' if imm & 0x80 else f'_q[{(imm >> 4) & 3}]'};}}")
            return out
        if m in ("vpermd", "vpermps"):
            emit(f"{{y0_xmm _k[2]={{{lo(ops[1])},{hi(ops[1])}}},_s[2]={{{lo_src(ops[2])},{hi_src(ops[2])}}},_r[2];"
                 f"const uint32_t*_kd=(const uint32_t*)_k,*_sd=(const uint32_t*)_s;uint32_t*_rd=(uint32_t*)_r;for(int _i=0;_i<8;_i++)_rd[_i]=_sd[_kd[_i]&7];"
                 f"{lo(ops[0])}=_r[0];{hi(ops[0])}=_r[1];}}")
            return out
        if m in ("vpermq", "vpermpd"):
            imm = ops[2].imm
            emit(f"{{y0_xmm _s[2]={{{lo_src(ops[1])},{hi_src(ops[1])}}},_r[2];const uint64_t*_sq=(const uint64_t*)_s;uint64_t*_rq=(uint64_t*)_r;"
                 + "".join(f"_rq[{i}]=_sq[{(imm >> (2 * i)) & 3}];" for i in range(4)) + f"{lo(ops[0])}=_r[0];{hi(ops[0])}=_r[1];}}")
            return out
        if m in ("vcvtps2pd", "vcvtdq2pd"):
            base = m[1:]
            s = ld_n(ops[1], 16)
            t0 = self.shim(insn, base, [_Op(R, TMPX[1]), _Op(R, TMPX[2])])
            emit(f"{{y0_xmm _t0,_t1,_t2,_s={s};_t2=_s;{t0}{lo(ops[0])}=_t1;_t2.q[0]=_s.q[1];{t0}{hi(ops[0])}=_t1;}}")
            return out
        if m in ("vcvtpd2ps", "vcvtpd2dq", "vcvttpd2dq"):
            base = m[1:]
            t0 = self.shim(insn, base, [_Op(R, TMPX[1]), _Op(R, TMPX[2])])
            emit(f"{{y0_xmm _t0,_t1,_t2,_r,_a={lo_src(ops[1])},_b={hi_src(ops[1])};_t2=_a;{t0}_r.q[0]=_t1.q[0];_t2=_b;{t0}_r.q[1]=_t1.q[0];")
            i = XMM[ops[0].reg]
            emit(f"c->xmm[{i}]=_r;memset(&c->ymmh[{i}],0,16);}}")
            return out
        pm = re.fullmatch(r"vpmov([sz])x(bw|bd|bq|wd|wq|dq)", m)
        if pm:
            ratio = {"bw": 2, "bd": 4, "bq": 8, "wd": 2, "wq": 4, "dq": 2}[pm.group(2)]
            n = 32 // ratio
            k = 16 // ratio
            t0 = self.shim(insn, m[1:], [_Op(R, TMPX[1]), _Op(R, TMPX[2])])
            emit(f"{{y0_xmm _t0,_t1,_t2,_s={ld_n(ops[1], n)};_t2=_s;{t0}{lo(ops[0])}=_t1;memset(&_t2,0,16);memcpy(_t2.b,_s.b+{k},{16 - k});{t0}{hi(ops[0])}=_t1;}}")
            return out
        if m == "vcvtph2ps":
            n = 8 if isy(ops[0]) else 4
            s = ld_n(ops[1], 16 if n == 8 else 8)
            emit(f"{{y0_xmm _s={s},_r[2];for(int _i=0;_i<{n};_i++){{__fp16 _h;memcpy(&_h,&_s.w[_i],2);((float*)_r)[_i]=(float)_h;}}")
            if n == 8:
                emit(f"{lo(ops[0])}=_r[0];{hi(ops[0])}=_r[1];}}")
            else:
                emit(f"c->xmm[{XMM[ops[0].reg]}]=_r[0];memset(&c->ymmh[{XMM[ops[0].reg]}],0,16);}}")
            return out
        if m == "vcvtps2ph":
            n = 8 if isy(ops[1]) else 4
            imm = ops[2].imm
            rm = "(int)((c->mxcsr>>13)&3)" if imm & 4 else str(imm & 3)
            emit(f"{{y0_xmm _s[2]={{{lo(ops[1])},{hi(ops[1]) if n == 8 else '{0}'}}},_r={{0}};for(int _i=0;_i<{n};_i++)_r.w[_i]=y0_f2h(((float*)_s)[_i],{rm});")
            if ops[0].type == R:
                emit(f"c->xmm[{XMM[ops[0].reg]}]=_r;memset(&c->ymmh[{XMM[ops[0].reg]}],0,16);}}")
            elif n == 8:
                emit(f"Y0_ST(y0_xmm,{addr(ops[0])},_r);}}")
            else:
                emit(f"Y0_ST(uint64_t,{addr(ops[0])},_r.q[0]);}}")
            return out
        if m in ("vmovmskps", "vmovmskpd", "vpmovmskb"):
            u, n, top = {"vmovmskps": ("d", 4, 31), "vmovmskpd": ("q", 2, 63), "vpmovmskb": ("b", 16, 7)}[m]
            emit(f"{{y0_xmm _v[2]={{{lo(ops[1])},{hi(ops[1])}}};uint64_t _g=0;for(int _k=0;_k<2;_k++)for(int _i=0;_i<{n};_i++)_g|=(uint64_t)((_v[_k].{u}[_i]>>{top})&1)<<(_k*{n}+_i);")
            emit(self.wr(ops[0], insn, "_g", 4) + "}")
            return out
        if m in ("vptest", "vtestps", "vtestpd"):
            sh = {"vptest": None, "vtestps": 31, "vtestpd": 63}[m]
            u = "d" if m == "vtestps" else "q"
            cnt = 8 if u == "d" else 4
            emit(f"{{y0_xmm _a[2]={{{lo(ops[0])},{hi(ops[0])}}},_b[2]={{{lo_src(ops[1])},{hi_src(ops[1])}}};int _z=1,_c=1;")
            if sh is None:
                emit("const uint64_t*_A=(const uint64_t*)_a,*_B=(const uint64_t*)_b;for(int _i=0;_i<4;_i++){if(_A[_i]&_B[_i])_z=0;if(~_A[_i]&_B[_i])_c=0;}")
            else:
                t = f"uint{sh + 1}_t"
                emit(f"const {t}*_A=(const {t}*)_a,*_B=(const {t}*)_b;for(int _i=0;_i<{cnt};_i++){{if((_A[_i]&_B[_i])>>{sh})_z=0;if((~_A[_i]&_B[_i])>>{sh})_c=0;}}")
            emit("c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_OF|Y0_AF|Y0_PF);c->fundef=0;if(_z)c->rflags|=Y0_ZF;if(_c)c->rflags|=Y0_CF;}")
            return out
        g = re.fullmatch(r"v(p?)gather([dq])(ps|pd|d|q)", m)
        if g:
            idx_w = 4 if g.group(2) == "d" else 8
            el_w = 4 if g.group(3) in ("ps", "d") else 8
            dst, mem, mask = ops[0], ops[1], ops[2]
            idx_reg = mem.mem.index
            idx_is_y = idx_reg in YMM
            idx_i = YMM[idx_reg] if idx_is_y else XMM[idx_reg]
            dst_is_y = isy(dst)
            nidx = (32 if idx_is_y else 16) // idx_w
            nel = (32 if dst_is_y else 16) // el_w
            n = min(nidx, nel)
            base = self.addr(_Op(X.X86_OP_MEM, mem=_MemOff(mem.mem, 0, index=0), size=16), insn)
            dI = YMM[dst.reg] if dst_is_y else XMM[dst.reg]
            mI = YMM[mask.reg] if isy(mask) else XMM[mask.reg]
            it, et = f"int{idx_w * 8}_t", f"uint{el_w * 8}_t"
            emit(f"{{y0_xmm _D[2]={{c->xmm[{dI}],c->ymmh[{dI}]}},_M[2]={{c->xmm[{mI}],c->ymmh[{mI}]}},_I[2]={{c->xmm[{idx_i}],c->ymmh[{idx_i}]}};uint64_t _b={base};"
                 f"{et}*_d=({et}*)_D,*_m=({et}*)_M;const {it}*_x=(const {it}*)_I;"
                 f"for(int _i=0;_i<{n};_i++){{if((int{el_w * 8}_t)_m[_i]<0)_d[_i]=Y0_LD({et},_b+(uint64_t)((int64_t)_x[_i]*{mem.mem.scale}));_m[_i]=0;}}"
                 f"for(int _i={n};_i<{32 // el_w};_i++){{_m[_i]=0;{'_d[_i]=0;' if True else ''}}}"
                 f"c->xmm[{dI}]=_D[0];c->ymmh[{dI}]={'_D[1]' if dst_is_y else '(y0_xmm){0}'};c->xmm[{mI}]=_M[0];c->ymmh[{mI}]=(y0_xmm){{0}};}}")
            return out
        prev = getattr(self, "_in_ymm", False)
        self._in_ymm = True
        try:
            pre = []
            lo_ops, hi_ops = [], []
            slot = 1
            sh = YMM_IMM_SHIFT.get(m)
            for o in ops:
                if isy(o):
                    r = _Op(R, XMMREG[YMM[o.reg]])
                    lo_ops.append(r)
                    hi_ops.append(r)
                elif o.type == R and o.reg in XMM:
                    pre.append(f"_t{slot}=c->xmm[{XMM[o.reg]}];")
                    t = _Op(R, TMPX[slot])
                    lo_ops.append(t)
                    hi_ops.append(t)
                    slot += 1
                elif o.type == X.X86_OP_MEM and o.size == 32:
                    lo_ops.append(_Op(X.X86_OP_MEM, mem=_MemOff(o.mem, 0), size=16))
                    hi_ops.append(_Op(X.X86_OP_MEM, mem=_MemOff(o.mem, 16), size=16))
                elif o.type == X.X86_OP_IMM and sh:
                    lo_ops.append(_Op(X.X86_OP_IMM, imm=o.imm & ((1 << sh) - 1), size=1))
                    hi_ops.append(_Op(X.X86_OP_IMM, imm=(o.imm >> sh) & ((1 << sh) - 1), size=1))
                else:
                    lo_ops.append(o)
                    hi_ops.append(o)
            lo_txt = self.shim(insn, m, lo_ops)
            hi_txt = self.shim(insn, m, hi_ops)
            for i in sorted({YMM[o.reg] for o in ops if isy(o)}, reverse=True):
                hi_txt = hi_txt.replace(f"c->xmm[{i}]", f"c->ymmh[{i}]")
            return [f"{{y0_xmm _t1,_t2;{''.join(pre)}{lo_txt}{hi_txt}}}"]
        finally:
            self._in_ymm = prev

    def lift_vex128(self, insn):
        m = insn.mnemonic
        ops = insn.operands
        raw = bytes(insn.bytes)
        k = 0
        while k < len(raw) and raw[k] in LEGACY_PREFIX:
            k += 1
        if k < len(raw) and raw[k] == 0x62:
            raise Unsupported(m)
        for o in ops:
            if o.type == X.X86_OP_REG and o.reg not in XMM and self.gpr(o.reg) is None:
                raise Unsupported(m)
            if o.type == X.X86_OP_MEM and o.size > 16:
                raise Unsupported(m)
        base = {"vpblendd": "blendps"}.get(m, m[1:])
        out = []
        emit = out.append

        def xr(o):
            return f"c->xmm[{XMM[o.reg]}]"

        def src(o, w=16):
            if o.type == X.X86_OP_REG:
                return xr(o)
            if w == 16:
                return f"Y0_LD(y0_xmm,{self.addr(o, insn)})"
            return f"((y0_xmm){{.q={{(uint64_t)Y0_LD(uint{w * 8}_t,{self.addr(o, insn)}),0}}}})"

        if m == "vzeroupper":
            return ["memset(c->ymmh,0,sizeof(c->ymmh));"]
        if m == "vzeroall":
            return ["memset(c->xmm,0,sizeof(c->xmm));memset(c->ymmh,0,sizeof(c->ymmh));"]
        if m in ("vldmxcsr", "vstmxcsr"):
            return self._lift_insn(_Insn(insn, base, ops), None)
        if m in ("vblendvps", "vblendvpd", "vpblendvb"):
            emit(f"{xr(ops[0])}=y0_{base}({xr(ops[1])},{src(ops[2])},{xr(ops[3])});")
            return out
        if m.startswith("vbroadcastss") or m.startswith("vpbroadcast"):
            u, w = {"vbroadcastss": ("d", 4), "vpbroadcastb": ("b", 1), "vpbroadcastw": ("w", 2), "vpbroadcastd": ("d", 4), "vpbroadcastq": ("q", 8)}[m]
            v = f"{xr(ops[1])}.{u}[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint{w * 8}_t,{self.addr(ops[1], insn)})"
            emit(f"{{uint{w * 8}_t _v={v};for(int _i=0;_i<{16 // w};_i++){xr(ops[0])}.{u}[_i]=_v;}}")
            return out
        if m in ("vpermilps", "vpermilpd"):
            if ops[2].type == X.X86_OP_IMM:
                imm = ops[2].imm
                if m == "vpermilps":
                    emit(f"{{y0_xmm _b={src(ops[1])};{xr(ops[0])}=Y0_SHUF(_b,_b,{imm & 3},{(imm >> 2) & 3},{(imm >> 4) & 3},{(imm >> 6) & 3});}}")
                else:
                    emit(f"{{y0_xmm _b={src(ops[1])};{xr(ops[0])}=Y0_SHUFQ(_b,_b,{imm & 1},{(imm >> 1) & 1});}}")
                return out
            if m == "vpermilps":
                emit(f"{{y0_xmm _a={xr(ops[1])},_k={src(ops[2])},_r;for(int _i=0;_i<4;_i++)_r.d[_i]=_a.d[_k.d[_i]&3];{xr(ops[0])}=_r;}}")
            else:
                emit(f"{{y0_xmm _a={xr(ops[1])},_k={src(ops[2])},_r;for(int _i=0;_i<2;_i++)_r.q[_i]=_a.q[(_k.q[_i]>>1)&1];{xr(ops[0])}=_r;}}")
            return out
        if m in ("vmaskmovps", "vmaskmovpd", "vpmaskmovd", "vpmaskmovq"):
            u, w = ("q", 8) if m[-1] in "dq" and m != "vpmaskmovd" else ("d", 4)
            t = f"uint{w * 8}_t"
            if ops[0].type == X.X86_OP_MEM:
                a = self.addr(ops[0], insn)
                emit(f"{{y0_xmm _k={xr(ops[1])},_v={xr(ops[2])};uint64_t _p={a};for(int _i=0;_i<{16 // w};_i++)if(_k.s{u}[_i]<0)Y0_ST({t},_p+{w}*_i,_v.{u}[_i]);}}")
            else:
                a = self.addr(ops[2], insn)
                emit(f"{{y0_xmm _k={xr(ops[1])},_r;uint64_t _p={a};for(int _i=0;_i<{16 // w};_i++)_r.{u}[_i]=_k.s{u}[_i]<0?Y0_LD({t},_p+{w}*_i):0;{xr(ops[0])}=_r;}}")
            return out
        if m in ("vtestps", "vtestpd"):
            sh = 31 if m == "vtestps" else 63
            u = "d" if m == "vtestps" else "q"
            emit(f"{{y0_xmm _a={xr(ops[0])},_b={src(ops[1])};int _z=1,_c=1;for(int _i=0;_i<{4 if u == 'd' else 2};_i++){{if((_a.{u}[_i]&_b.{u}[_i])>>{sh})_z=0;if((~_a.{u}[_i]&_b.{u}[_i])>>{sh})_c=0;}}")
            emit("c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_OF|Y0_AF|Y0_PF);c->fundef=0;if(_z)c->rflags|=Y0_ZF;if(_c)c->rflags|=Y0_CF;}")
            return out
        if m in ("vpsllvd", "vpsrlvd", "vpsravd", "vpsllvq", "vpsrlvq"):
            u, w = ("d", 32) if m[-1] == "d" else ("q", 64)
            if "sll" in m:
                e = f"_k.{u}[_i]>{w - 1}?0:_a.{u}[_i]<<_k.{u}[_i]"
            elif "srl" in m:
                e = f"_k.{u}[_i]>{w - 1}?0:_a.{u}[_i]>>_k.{u}[_i]"
            else:
                e = f"(uint{w}_t)(_a.s{u}[_i]>>(_k.{u}[_i]>{w - 1}?{w - 1}:_k.{u}[_i]))"
            emit(f"{{y0_xmm _a={xr(ops[1])},_k={src(ops[2])},_r;for(int _i=0;_i<{128 // w};_i++)_r.{u}[_i]={e};{xr(ops[0])}=_r;}}")
            return out
        if m.startswith("vcmp") and m[-2:] in ("ps", "pd", "ss", "sd") and m[4:-2] in AVX_PRED + [""]:
            suff = m[-2:]
            p = ops[3].imm & 31 if m[4:-2] == "" else AVX_PRED.index(m[4:-2])
            is_d = suff[1] == "d"
            u, bits = ("q", 64) if is_d else ("d", 32)
            n = (2 if is_d else 4) if suff[0] == "p" else 1
            w = 16 if suff[0] == "p" else bits // 8
            emit(f"{{y0_xmm _a={xr(ops[1])},_b={src(ops[2], w)},_r=_a;for(int _i=0;_i<{n};_i++)_r.{u}[_i]=y0_fcmp{bits}(_a.{u}[_i],_b.{u}[_i],{p & 15})?~(uint{bits}_t)0:0;{xr(ops[0])}=_r;}}")
            return out
        fas = re.fullmatch(r"vfm(addsub|subadd)(132|213|231)(ps|pd)", m)
        if fas:
            kind, form, suff = fas.groups()
            u, bits, n = ("q", 64, 2) if suff == "pd" else ("d", 32, 4)
            x, y, z = {"132": ("_A", "_C", "_B"), "213": ("_B", "_A", "_C"), "231": ("_B", "_C", "_A")}[form]
            na = "((_i&1)==0)" if kind == "addsub" else "((_i&1)!=0)"
            lane = lambda v: f"{v}.{u}[_i]"
            emit(f"{{y0_xmm _A={xr(ops[0])},_B={xr(ops[1])},_C={src(ops[2])},_r=_A;for(int _i=0;_i<{n};_i++)"
                 f"_r.{u}[_i]=y0_fma{bits}({lane(x)},{lane(y)},{lane(z)},0,{na},{lane('_A')},{lane('_B')},{lane('_C')});{xr(ops[0])}=_r;}}")
            return out
        fma = re.fullmatch(r"vf(n?)m(add|sub)(132|213|231)(ps|pd|ss|sd)", m)
        if fma:
            nm, kind, form, suff = fma.groups()
            is_d = suff[1] == "d"
            u, bits = ("q", 64) if is_d else ("d", 32)
            n = (2 if is_d else 4) if suff[0] == "p" else 1
            w = 16 if suff[0] == "p" else bits // 8
            x, y, z = {"132": ("_A", "_C", "_B"), "213": ("_B", "_A", "_C"), "231": ("_B", "_C", "_A")}[form]
            na = 1 if kind == "sub" else 0
            lane = lambda v: f"{v}.{u}[_i]"
            emit(f"{{y0_xmm _A={xr(ops[0])},_B={xr(ops[1])},_C={src(ops[2], w)},_r=_A;for(int _i=0;_i<{n};_i++)"
                 f"_r.{u}[_i]=y0_fma{bits}({lane(x)},{lane(y)},{lane(z)},{1 if nm else 0},{na},{lane('_A')},{lane('_B')},{lane('_C')});{xr(ops[0])}=_r;}}")
            return out
        nds = len(ops) >= 3 and ops[1].type == X.X86_OP_REG and ops[1].reg in XMM and m not in VEX_UNARY
        if m in ("vmovss", "vmovsd", "vmovlps", "vmovhps", "vmovlpd", "vmovhpd") and len(ops) == 3:
            nds = True
        if not nds:
            return self.lift_sse(_Insn(insn, base, ops), None)
        fops = [_Op(X.X86_OP_REG, TMPX[0])] + list(ops[2:])
        return [f"{{y0_xmm _t0={xr(ops[1])};{self.shim(insn, base, fops)}{xr(ops[0])}=_t0;}}"]

    def lift_sse(self, insn, local_labels):
        m = insn.mnemonic
        ops = insn.operands
        out = []
        emit = out.append
        if m.startswith("v"):
            return self.lift_vex(insn)
        if m in ("andn", "bzhi", "mulx", "shlx", "shrx", "sarx", "rorx", "blsr", "blsi", "blsmsk", "bextr", "pdep", "pext", "adcx", "adox", "movbe", "crc32"):
            return self.lift_bmi(insn)
        if m in ("emms", "femms", "movq2dq", "movdq2q", "maskmovq", "movntq") or any(o.type == X.X86_OP_REG and o.reg in MMX for o in ops):
            return self.lift_mmx(insn)

        def rx(op):
            if op.type == X.X86_OP_REG and op.reg in XMM:
                return f"c->xmm[{XMM[op.reg]}]"
            raise Unsupported("expected xmm reg")

        def ld_xmm_or_mem(op, bits=128):
            if op.type == X.X86_OP_REG and op.reg in XMM:
                return f"c->xmm[{XMM[op.reg]}]"
            if op.type == X.X86_OP_MEM:
                return f"Y0_LD(y0_xmm,{self.addr(op, insn)})"
            raise Unsupported("xmm src")

        if m in ("movaps", "movapd", "movups", "movupd", "movdqa", "movdqu", "movntps", "movntpd", "movntdq", "movntdqa"):
            d, s = ops[0], ops[1]
            if d.type == X.X86_OP_REG and d.reg in XMM and s.type == X.X86_OP_REG and s.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}]=c->xmm[{XMM[s.reg]}];")
            elif d.type == X.X86_OP_REG and d.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}]=Y0_LD(y0_xmm,{self.addr(s, insn)});")
            else:
                emit(f"Y0_ST(y0_xmm,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}]);")
            return out
        if m in ("pcmpistri", "pcmpistrm", "pcmpestri", "pcmpestrm"):
            expl = 1 if "estr" in m else 0
            raw = bytes(insn.bytes)
            pre = raw[:raw.index(0x0f)] if 0x0f in raw else b""
            w64 = 1 if any(0x48 <= x <= 0x4f for x in pre) else 0
            emit(f"y0_pcmpstr(c,{rx(ops[0])},{ld_xmm_or_mem(ops[1])},{ops[2].imm & 0xff},{expl},{w64},{1 if m.endswith('m') else 0});")
            return out
        if m in ("dpps", "dppd"):
            imm = ops[2].imm
            d = rx(ops[0])
            src = ld_xmm_or_mem(ops[1])
            if m == "dpps":
                pr = "".join(f"float _p{i}=({(imm >> (4 + i)) & 1})?y0_f32(_a.d[{i}])*y0_f32(_b.d[{i}]):0.0f;" for i in range(4))
                emit(f"{{y0_xmm _a={d},_b={src},_r;{pr}float _s=(_p0+_p1)+(_p2+_p3);uint32_t _u=y0_u32(_s);"
                     + "".join(f"_r.d[{i}]={'_u' if (imm >> i) & 1 else '0'};" for i in range(4)) + f"{d}=_r;}}")
            else:
                pr = "".join(f"double _p{i}=({(imm >> (4 + i)) & 1})?y0_f64(_a.q[{i}])*y0_f64(_b.q[{i}]):0.0;" for i in range(2))
                emit(f"{{y0_xmm _a={d},_b={src},_r;{pr}uint64_t _u=y0_u64(_p0+_p1);"
                     + "".join(f"_r.q[{i}]={'_u' if (imm >> i) & 1 else '0'};" for i in range(2)) + f"{d}=_r;}}")
            return out
        if m in ("movss", "movsd"):
            lane, w = ("d", 4) if m == "movss" else ("q", 8)
            d, s = ops[0], ops[1]
            if d.type == X.X86_OP_REG and d.reg in XMM and s.type == X.X86_OP_REG and s.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}].{lane}[0]=c->xmm[{XMM[s.reg]}].{lane}[0];")
            elif d.type == X.X86_OP_REG and d.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}].q[0]=0;c->xmm[{XMM[d.reg]}].q[1]=0;c->xmm[{XMM[d.reg]}].{lane}[0]=Y0_LD(uint{w * 8}_t,{self.addr(s, insn)});")
            else:
                emit(f"Y0_ST(uint{w * 8}_t,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}].{lane}[0]);")
            return out
        if m in ("movd", "movq"):
            lane, w = ("d", 4) if m == "movd" else ("q", 8)
            d, s = ops[0], ops[1]
            dx = d.type == X.X86_OP_REG and d.reg in XMM
            sx = s.type == X.X86_OP_REG and s.reg in XMM
            if dx and not sx:
                emit(f"c->xmm[{XMM[d.reg]}].q[0]=0;c->xmm[{XMM[d.reg]}].q[1]=0;c->xmm[{XMM[d.reg]}].{lane}[0]={self.rd(s, insn, w)};")
            elif sx and not dx:
                if d.type == X.X86_OP_REG:
                    emit(self.wr(d, insn, f"c->xmm[{XMM[s.reg]}].{lane}[0]", w))
                else:
                    emit(f"Y0_ST(uint{w * 8}_t,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}].{lane}[0]);")
            elif dx and sx and m == "movq":
                emit(f"c->xmm[{XMM[d.reg]}].q[0]=c->xmm[{XMM[s.reg]}].q[0];c->xmm[{XMM[d.reg]}].q[1]=0;")
            else:
                raise Unsupported("movd/q form")
            return out

        packed = {
            "addps": ("f", 4, "y0_add32"), "subps": ("f", 4, "y0_sub32"),
            "mulps": ("f", 4, "y0_mul32"), "divps": ("f", 4, "y0_div32"),
            "minps": ("f", 4, "y0_min32"), "maxps": ("f", 4, "y0_max32"),
            "addpd": ("g", 2, "y0_add64"), "subpd": ("g", 2, "y0_sub64"),
            "mulpd": ("g", 2, "y0_mul64"), "divpd": ("g", 2, "y0_div64"),
            "minpd": ("g", 2, "y0_min64"), "maxpd": ("g", 2, "y0_max64"),
        }
        if m in packed:
            s = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{s});")
            return out
        scalar = {
            "addss": ("d", "y0_add32", 32), "subss": ("d", "y0_sub32", 32),
            "mulss": ("d", "y0_mul32", 32), "divss": ("d", "y0_div32", 32),
            "minss": ("d", "y0_min32", 32), "maxss": ("d", "y0_max32", 32),
            "addsd": ("q", "y0_add64", 64), "subsd": ("q", "y0_sub64", 64),
            "mulsd": ("q", "y0_mul64", 64), "divsd": ("q", "y0_div64", 64),
            "minsd": ("q", "y0_min64", 64), "maxsd": ("q", "y0_max64", 64),
        }
        if m in scalar:
            u, fn, bits = scalar[m]
            w = bits // 8
            if ops[1].type == X.X86_OP_MEM:
                b = f"Y0_LD(uint{bits}_t,{self.addr(ops[1], insn)})"
            else:
                b = f"c->xmm[{XMM[ops[1].reg]}].{u}[0]"
            emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[0]={fn}(c->xmm[{XMM[ops[0].reg]}].{u}[0],{b});")
            return out
        if m in ("sqrtss", "sqrtsd"):
            u, fn = ("d", "y0_sqrt32") if m == "sqrtss" else ("q", "y0_sqrt64")
            b = f"c->xmm[{XMM[ops[1].reg]}].{u}[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint{32 if m=='sqrtss' else 64}_t,{self.addr(ops[1], insn)})"
            emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[0]={fn}({b});")
            return out
        if m in ("sqrtps", "rsqrtps", "rcpps", "sqrtpd"):
            s = ld_xmm_or_mem(ops[1])
            emit(f"c->xmm[{XMM[ops[0].reg]}]=y0_{m}({s});")
            return out
        if m in ("xorps", "xorpd", "pxor", "andps", "andpd", "pand", "orps", "orpd", "por", "andnps", "andnpd", "pandn"):
            fn = "pxor" if m in ("xorps", "xorpd", "pxor") else "pand" if m in ("andps", "andpd", "pand") else "por" if m in ("orps", "orpd", "por") else "pandn"
            s = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{fn}(c->xmm[{di}],{s});")
            return out
        if m in ("comiss", "ucomiss", "comisd", "ucomisd"):
            if m.endswith("ss"):
                u, bits, cmp = "d", 32, "y0_fcmp32"
            else:
                u, bits, cmp = "q", 64, "y0_fcmp64"
            a = f"c->xmm[{XMM[ops[0].reg]}].{u}[0]"
            b = f"c->xmm[{XMM[ops[1].reg]}].{u}[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint{bits}_t,{self.addr(ops[1], insn)})"
            emit(f"{{uint{bits}_t _a={a},_b={b};c->rflags&=~(Y0_ZF|Y0_PF|Y0_CF|Y0_SF|Y0_OF|Y0_AF);")
            emit(f"if({cmp}(_a,_b,3))c->rflags|=(Y0_ZF|Y0_PF|Y0_CF);")
            emit(f"else if({cmp}(_a,_b,1))c->rflags|=Y0_CF;")
            emit(f"else if({cmp}(_a,_b,0))c->rflags|=Y0_ZF;c->fundef=0;}}")
            return out
        cvt = {
            "cvtss2si": ("si", 32, 4), "cvtsd2si": ("si", 64, 8),
            "cvttss2si": ("tsi", 32, 4), "cvttsd2si": ("tsi", 64, 8),
        }
        if m in cvt:
            kind, bits, w = cvt[m]
            osz = self.opsz(ops[0])
            src = f"c->xmm[{XMM[ops[1].reg]}].{'d' if bits == 32 else 'q'}[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint{bits}_t,{self.addr(ops[1], insn)})"
            t = ("t" if kind == "tsi" else "")
            fn = f"y0_cvt{t}{osz * 8}_f{bits}"
            emit(self.wr(ops[0], insn, f"{fn}({src})", osz))
            return out
        if m in ("cvtsi2ss", "cvtsi2sd"):
            u = "d" if m.endswith("ss") else "q"
            ssz = self.opsz(ops[1])
            src = self.rd(ops[1], insn, ssz)
            conv = f"({ST[ssz]})({src})"
            if m.endswith("ss"):
                emit(f"c->xmm[{XMM[ops[0].reg]}].d[0]=y0_u32((float)({conv}));")
            else:
                emit(f"c->xmm[{XMM[ops[0].reg]}].q[0]=y0_u64((double)({conv}));")
            return out
        if m in ("cvtss2sd", "cvtsd2ss"):
            if m == "cvtss2sd":
                src = f"c->xmm[{XMM[ops[1].reg]}].d[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint32_t,{self.addr(ops[1], insn)})"
                emit(f"c->xmm[{XMM[ops[0].reg]}].q[0]=y0_f32to64({src});")
            else:
                src = f"c->xmm[{XMM[ops[1].reg]}].q[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint64_t,{self.addr(ops[1], insn)})"
                emit(f"c->xmm[{XMM[ops[0].reg]}].d[0]=y0_f64to32({src});")
            return out
        if m in ("cvtdq2ps", "cvttps2dq", "cvtps2dq"):
            emit(f"c->xmm[{XMM[ops[0].reg]}]=y0_{m}({ld_xmm_or_mem(ops[1])});")
            return out
        if m == "shufps":
            s = ld_xmm_or_mem(ops[1])
            imm = ops[2].imm
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=Y0_SHUF(c->xmm[{di}],{s},{imm & 3},{(imm >> 2) & 3},{4 + ((imm >> 4) & 3)},{4 + ((imm >> 6) & 3)});")
            return out
        if m == "pshufd":
            s = ld_xmm_or_mem(ops[1])
            imm = ops[2].imm
            emit(f"{{y0_xmm _b={s};c->xmm[{XMM[ops[0].reg]}]=Y0_SHUF(_b,_b,{imm & 3},{(imm >> 2) & 3},{(imm >> 4) & 3},{(imm >> 6) & 3});}}")
            return out
        if m in ("unpcklps", "unpckhps", "unpcklpd", "unpckhpd", "punpcklqdq", "punpckhqdq"):
            fn = {"unpcklps": "punpckldq", "unpckhps": "punpckhdq", "unpcklpd": "punpcklqdq", "unpckhpd": "punpckhqdq"}.get(m, m)
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{fn}(c->xmm[{di}],{ld_xmm_or_mem(ops[1])});")
            return out
        if m in ("movmskps", "movmskpd"):
            emit(self.wr(ops[0], insn, f"y0_{m}(c->xmm[{XMM[ops[1].reg]}])", self.opsz(ops[0])))
            return out
        if m in ("haddps", "hsubps", "haddpd", "hsubpd", "addsubps", "addsubpd"):
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{ld_xmm_or_mem(ops[1])});")
            return out
        if m in ("movshdup", "movsldup"):
            k = 1 if m == "movshdup" else 0
            emit(f"{{y0_xmm _b={ld_xmm_or_mem(ops[1])};c->xmm[{XMM[ops[0].reg]}]=Y0_SHUF(_b,_b,{k},{k},{k + 2},{k + 2});}}")
            return out
        if m == "shufpd":
            imm = ops[2].imm
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=Y0_SHUFQ(c->xmm[{di}],{ld_xmm_or_mem(ops[1])},{imm & 1},{2 + ((imm >> 1) & 1)});")
            return out
        if m in ("rcpss", "rsqrtss"):
            b = f"c->xmm[{XMM[ops[1].reg]}].d[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint32_t,{self.addr(ops[1], insn)})"
            emit(f"c->xmm[{XMM[ops[0].reg]}].d[0]=y0_{m[:-2]}32({b});")
            return out
        if m in ("pslldq", "psrldq"):
            imm = ops[1].imm
            if imm >= 16:
                emit(f"c->xmm[{XMM[ops[0].reg]}].q[0]=0;c->xmm[{XMM[ops[0].reg]}].q[1]=0;")
            else:
                sh = imm * 8
                if m == "pslldq":
                    emit(f"{{__uint128_t _v=((__uint128_t)c->xmm[{XMM[ops[0].reg]}].q[1]<<64)|c->xmm[{XMM[ops[0].reg]}].q[0];_v<<={sh};c->xmm[{XMM[ops[0].reg]}].q[0]=(uint64_t)_v;c->xmm[{XMM[ops[0].reg]}].q[1]=(uint64_t)(_v>>64);}}")
                else:
                    emit(f"{{__uint128_t _v=((__uint128_t)c->xmm[{XMM[ops[0].reg]}].q[1]<<64)|c->xmm[{XMM[ops[0].reg]}].q[0];_v>>={sh};c->xmm[{XMM[ops[0].reg]}].q[0]=(uint64_t)_v;c->xmm[{XMM[ops[0].reg]}].q[1]=(uint64_t)(_v>>64);}}")
            return out
        if m in ("movdqu", "lddqu"):
            d, s = ops[0], ops[1]
            if d.type == X.X86_OP_REG and d.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}]={ld_xmm_or_mem(s)};")
            else:
                emit(f"Y0_ST(y0_xmm,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}]);")
            return out
        if m == "maskmovdqu":
            v, k = XMM[ops[0].reg], XMM[ops[1].reg]
            emit(f"{{y0_xmm _v=c->xmm[{v}],_k=c->xmm[{k}];for(int _i=0;_i<16;_i++)if(_k.b[_i]&0x80)Y0_ST(uint8_t,c->rdi+_i,_v.b[_i]);}}")
            return out
        if m == "movnti":
            emit(self.wr(ops[0], insn, self.rd(ops[1], insn, self.opsz(ops[1])), self.opsz(ops[1])))
            return out
        if m == "insertps":
            imm = ops[2].imm
            cs = (imm >> 6) & 3
            cd = (imm >> 4) & 3
            zmask = imm & 15
            if ops[1].type == X.X86_OP_MEM:
                src = f"Y0_LD(uint32_t,{self.addr(ops[1], insn)})"
            else:
                src = f"c->xmm[{XMM[ops[1].reg]}].d[{cs}]"
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}].d[{cd}]={src};")
            for i in range(4):
                if zmask & (1 << i):
                    emit(f"c->xmm[{di}].d[{i}]=0;")
            return out
        if m == "extractps":
            imm = ops[2].imm & 3
            emit(self.wr(ops[0], insn, f"c->xmm[{XMM[ops[1].reg]}].d[{imm}]", 4))
            return out
        if m in ("pinsrd", "pinsrq", "pinsrw", "pinsrb"):
            lane = {"pinsrb": ("b", 16), "pinsrw": ("w", 8), "pinsrd": ("d", 4), "pinsrq": ("q", 2)}[m]
            u, n = lane
            w = {"pinsrb": 1, "pinsrw": 2, "pinsrd": 4, "pinsrq": 8}[m]
            idx = ops[2].imm & (n - 1)
            emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[{idx}]={self.rd(ops[1], insn, w)};")
            return out
        if m in ("pextrd", "pextrq", "pextrw", "pextrb"):
            lane = {"pextrb": ("b", 16, 1), "pextrw": ("w", 8, 2), "pextrd": ("d", 4, 4), "pextrq": ("q", 2, 8)}[m]
            u, n, w = lane
            idx = ops[2].imm & (n - 1)
            emit(self.wr(ops[0], insn, f"c->xmm[{XMM[ops[1].reg]}].{u}[{idx}]", w))
            return out
        CMPPRED = {"eq": 0, "lt": 1, "le": 2, "unord": 3, "neq": 4, "nlt": 5, "nle": 6, "ord": 7}
        if (m.startswith("cmp") and (m.endswith("ps") or m.endswith("ss") or m.endswith("pd") or m.endswith("sd"))
                and (m not in ("cmpsb", "cmpsw", "cmpsd", "cmpsq") or (m == "cmpsd" and ops and ops[0].type == X.X86_OP_REG and ops[0].reg in XMM))) or m in ("cmpps", "cmpss", "cmppd"):
            suff = m[-2:]
            mid = m[3:-2]
            if mid in CMPPRED:
                pred = CMPPRED[mid]
                immform = False
            else:
                pred = None
                immform = True
            is_d = suff in ("pd", "sd")
            u = "q" if is_d else "d"
            cmp = "y0_fcmp64" if is_d else "y0_fcmp32"
            allone = "0xffffffffffffffffull" if is_d else "0xffffffffu"
            n = (2 if is_d else 4) if suff[0] == "p" else 1
            s = ld_xmm_or_mem(ops[1])
            if immform:
                pred = ops[2].imm & 7
            if suff in ("ps", "pd"):
                di = XMM[ops[0].reg]
                emit(f"c->xmm[{di}]=y0_cmp{suff}(c->xmm[{di}],{s},{pred});")
                return out
            emit(f"{{y0_xmm _b={s},_a=c->xmm[{XMM[ops[0].reg]}];")
            for i in range(n):
                emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[{i}]={cmp}(_a.{u}[{i}],_b.{u}[{i}],{pred})?{allone}:0;")
            emit("}")
            return out
        if m in ("blendps", "blendpd"):
            imm = ops[2].imm
            di = XMM[ops[0].reg]
            s = ld_xmm_or_mem(ops[1])
            if m == "blendps":
                idx = ",".join(str(4 * ((imm >> k) & 1) + k) for k in range(4))
                emit(f"c->xmm[{di}]=Y0_SHUF(c->xmm[{di}],{s},{idx});")
            else:
                idx = ",".join(str(2 * ((imm >> k) & 1) + k) for k in range(2))
                emit(f"c->xmm[{di}]=Y0_SHUFQ(c->xmm[{di}],{s},{idx});")
            return out
        if m in ("aesenc", "aesenclast", "aesdec", "aesdeclast"):
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{ld_xmm_or_mem(ops[1])});")
            return out
        if m == "aesimc":
            emit(f"c->xmm[{XMM[ops[0].reg]}]=y0_aesimc({ld_xmm_or_mem(ops[1])});")
            return out
        if m == "aeskeygenassist":
            emit(f"c->xmm[{XMM[ops[0].reg]}]=y0_aeskeygenassist({ld_xmm_or_mem(ops[1])},{ops[2].imm & 0xff}u);")
            return out
        if m == "pclmulqdq":
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_pclmulqdq(c->xmm[{di}],{ld_xmm_or_mem(ops[1])},{ops[2].imm & 0x11});")
            return out
        if m == "mpsadbw":
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_mpsadbw(c->xmm[{di}],{ld_xmm_or_mem(ops[1])},{ops[2].imm & 7});")
            return out
        if m == "pblendw":
            imm = ops[2].imm
            di = XMM[ops[0].reg]
            idx = ",".join(str(k + 8 * ((imm >> k) & 1)) for k in range(8))
            emit(f"{{y0_xmm _b={ld_xmm_or_mem(ops[1])};c->xmm[{di}]=y0_x16(__builtin_shufflevector(y0_v16(c->xmm[{di}]),y0_v16(_b),{idx}));}}")
            return out
        if m == "ptest":
            emit(f"{{y0_xmm _a=c->xmm[{XMM[ops[0].reg]}],_b={ld_xmm_or_mem(ops[1])};c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_OF|Y0_AF|Y0_PF);c->fundef=0;")
            emit("if(!((_a.q[0]&_b.q[0])|(_a.q[1]&_b.q[1])))c->rflags|=Y0_ZF;if(!((~_a.q[0]&_b.q[0])|(~_a.q[1]&_b.q[1])))c->rflags|=Y0_CF;}")
            return out
        if m == "pblendvb":
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_pblendvb(c->xmm[{di}],{ld_xmm_or_mem(ops[1])},c->xmm[0]);")
            return out
        if m in ("blendvps", "blendvpd"):
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{ld_xmm_or_mem(ops[1])},c->xmm[0]);")
            return out
        if m in ("roundps", "roundpd", "roundss", "roundsd"):
            u, bits, fn = ("q", 64, "y0_round64") if m[-1] == "d" else ("d", 32, "y0_round32")
            n = (2 if u == "q" else 4) if m.startswith("roundp") else 1
            mode = ops[2].imm
            if n > 1:
                emit(f"c->xmm[{XMM[ops[0].reg]}]=y0_{m}({ld_xmm_or_mem(ops[1])},{mode});")
            else:
                src = f"c->xmm[{XMM[ops[1].reg]}].{u}[0]" if ops[1].type == X.X86_OP_REG else f"Y0_LD(uint{bits}_t,{self.addr(ops[1], insn)})"
                emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[0]={fn}({src},{mode});")
            return out
        if m in ("psllw", "pslld", "psllq", "psrlw", "psrld", "psrlq", "psraw", "psrad"):
            if ops[1].type == X.X86_OP_IMM:
                cnt = f"{ops[1].imm & 0xff}ull"
            elif ops[1].type == X.X86_OP_REG and ops[1].reg in XMM:
                cnt = f"c->xmm[{XMM[ops[1].reg]}].q[0]"
            else:
                cnt = f"Y0_LD(uint64_t,{self.addr(ops[1], insn)})"
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{cnt});")
            return out
        if m in ("paddb", "paddw", "paddd", "paddq", "psubb", "psubw", "psubd", "psubq",
                 "pcmpeqb", "pcmpeqw", "pcmpeqd", "pcmpeqq", "pcmpgtb", "pcmpgtw", "pcmpgtd", "pcmpgtq",
                 "punpcklbw", "punpckhbw", "punpcklwd", "punpckhwd", "punpckldq", "punpckhdq",
                 "paddsb", "paddsw", "psubsb", "psubsw", "paddusb", "paddusw", "psubusb", "psubusw",
                 "pavgb", "pavgw", "pmullw", "pmulhw", "pmulhuw", "pmulld", "pmuludq", "pmaddwd", "psadbw",
                 "packsswb", "packuswb", "packssdw", "packusdw", "pmaddubsw", "pmulhrsw", "psignb", "psignw", "psignd",
                 "phaddw", "phaddd", "phsubw", "phsubd", "phaddsw", "phsubsw", "pmuldq"):
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(c->xmm[{di}],{ld_xmm_or_mem(ops[1])});")
            return out
        if m in ("pshuflw", "pshufhw"):
            imm = ops[2].imm
            s = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            sel = [(imm >> (2 * k)) & 3 for k in range(4)]
            idx = sel + [4, 5, 6, 7] if m == "pshuflw" else [0, 1, 2, 3] + [4 + v for v in sel]
            emit(f"{{y0_xmm _b={s};c->xmm[{di}]=Y0_SHUFW(_b,{','.join(map(str, idx))});}}")
            return out
        if m == "pmovmskb":
            emit(self.wr(ops[0], insn, f"y0_pmovmskb(c->xmm[{XMM[ops[1].reg]}])", self.opsz(ops[0])))
            return out
        if m == "movddup":
            s = ops[1]
            di = XMM[ops[0].reg]
            if s.type == X.X86_OP_REG:
                emit(f"{{uint64_t _v=c->xmm[{XMM[s.reg]}].q[0];c->xmm[{di}].q[0]=_v;c->xmm[{di}].q[1]=_v;}}")
            else:
                emit(f"{{uint64_t _v=Y0_LD(uint64_t,{self.addr(s, insn)});c->xmm[{di}].q[0]=_v;c->xmm[{di}].q[1]=_v;}}")
            return out
        if m in ("movlps", "movlpd", "movhps", "movhpd"):
            lane = 1 if m.startswith("movh") else 0
            d, s = ops[0], ops[1]
            if d.type == X.X86_OP_MEM:
                emit(f"Y0_ST(uint64_t,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}].q[{lane}]);")
            else:
                emit(f"c->xmm[{XMM[d.reg]}].q[{lane}]=Y0_LD(uint64_t,{self.addr(s, insn)});")
            return out
        if m in ("bsf", "bsr"):
            sz = self.opsz(ops[0])
            src = self.rd(ops[1], insn, sz)
            fn = "__builtin_ctzll" if m == "bsf" else "__builtin_clzll"
            emit(f"{{uint64_t _s=({src})&{MASK[sz]};c->rflags&=~Y0_ZF;c->fundef=Y0_CF|Y0_OF|Y0_SF|Y0_AF|Y0_PF;if(!_s){{c->rflags|=Y0_ZF;" + ({True: self.wr(ops[0], insn, self.rd(ops[0], insn, 4), 4), False: ""}[sz == 4 and ops[0].type == X.X86_OP_REG]) + "}else{")
            if m == "bsf":
                emit(self.wr(ops[0], insn, "__builtin_ctzll(_s)", sz))
            else:
                emit(self.wr(ops[0], insn, f"(63-__builtin_clzll(_s))", sz))
            emit("}}")
            return out
        if m in ("popcnt",):
            sz = self.opsz(ops[0])
            src = self.rd(ops[1], insn, sz)
            emit(f"{{uint64_t _s=({src})&{MASK[sz]};c->rflags&=~(Y0_CF|Y0_OF|Y0_SF|Y0_AF|Y0_PF|Y0_ZF);c->fundef=0;if(!_s)c->rflags|=Y0_ZF;")
            emit(self.wr(ops[0], insn, "__builtin_popcountll(_s)", sz))
            emit("}")
            return out
        if m in ("tzcnt", "lzcnt"):
            sz = self.opsz(ops[0])
            w = sz * 8
            src = self.rd(ops[1], insn, sz)
            if m == "tzcnt":
                r = f"(_s?(uint64_t)__builtin_ctzll(_s):{w})"
            else:
                r = f"(_s?(uint64_t)(__builtin_clzll(_s)-{64 - w}):{w})"
            emit(f"{{uint64_t _s=({src})&{MASK[sz]};uint64_t _r={r};")
            emit("c->rflags&=~(Y0_CF|Y0_ZF);if(!_s)c->rflags|=Y0_CF;if(!_r)c->rflags|=Y0_ZF;c->fundef=Y0_OF|Y0_SF|Y0_AF|Y0_PF;")
            emit(self.wr(ops[0], insn, "_r", sz))
            emit("}")
            return out
        if m in ("cvtps2pd",):
            s = ops[1]
            src = f"c->xmm[{XMM[s.reg]}]" if s.type == X.X86_OP_REG else f"Y0_LD(y0_xmm,{self.addr(s, insn)})"
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_cvtps2pd({src});")
            return out
        if m in ("cvtpd2ps",):
            s = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_cvtpd2ps({s});")
            return out
        if m in ("cvtdq2pd",):
            s = ops[1]
            src = f"c->xmm[{XMM[s.reg]}]" if s.type == X.X86_OP_REG else f"Y0_LD(y0_xmm,{self.addr(s, insn)})"
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_cvtdq2pd({src});")
            return out
        if m in ("cvttpd2dq", "cvtpd2dq"):
            s = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            fn = "y0_cvtt32_f64" if m == "cvttpd2dq" else "y0_cvt32_f64"
            emit(f"{{y0_xmm _b={s};c->xmm[{di}].sd[0]={fn}(_b.q[0]);c->xmm[{di}].sd[1]={fn}(_b.q[1]);c->xmm[{di}].q[1]=0;}}")
            return out
        def bin_lanes(u, n, expr, src=None):
            sx = ld_xmm_or_mem(ops[1]) if src is None else src
            di = XMM[ops[0].reg]
            emit(f"{{y0_xmm _a=c->xmm[{di}],_b={sx},_r;")
            for i in range(n):
                emit(f"_r.{u}[{i}]=" + expr.format(a=f"_a.{u}[{i}]", b=f"_b.{u}[{i}]", sa=f"_a.s{u}[{i}]", sb=f"_b.s{u}[{i}]", i=i) + ";")
            emit(f"c->xmm[{di}]=_r;}}")
            return out
        MINMAX = {"pminub": ("b", 16, "<", False), "pmaxub": ("b", 16, ">", False),
                  "pminsb": ("b", 16, "<", True), "pmaxsb": ("b", 16, ">", True),
                  "pminuw": ("w", 8, "<", False), "pmaxuw": ("w", 8, ">", False),
                  "pminsw": ("w", 8, "<", True), "pmaxsw": ("w", 8, ">", True),
                  "pminud": ("d", 4, "<", False), "pmaxud": ("d", 4, ">", False),
                  "pminsd": ("d", 4, "<", True), "pmaxsd": ("d", 4, ">", True)}
        if m in MINMAX:
            u, n, op, sg = MINMAX[m]
            a, b = ("{sa}", "{sb}") if sg else ("{a}", "{b}")
            return bin_lanes(u, n, f"({a}){op}({b})?({{a}}):({{b}})")
        if m in ("pabsb", "pabsw", "pabsd"):
            u = m[-1]
            n = {"b": 16, "w": 8, "d": 4}[u]
            sx = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            emit(f"{{y0_xmm _b={sx},_r;")
            for i in range(n):
                emit(f"_r.{u}[{i}]=_b.s{u}[{i}]<0?-_b.s{u}[{i}]:_b.s{u}[{i}];")
            emit(f"c->xmm[{di}]=_r;}}")
            return out
        PMOV = {"bw": ("b", "w", 8), "bd": ("b", "d", 4), "bq": ("b", "q", 2),
                "wd": ("w", "d", 4), "wq": ("w", "q", 2), "dq": ("d", "q", 2)}
        if (m.startswith("pmovzx") or m.startswith("pmovsx")) and m[6:] in PMOV:
            su, du, n = PMOV[m[6:]]
            sg = m.startswith("pmovsx")
            if ops[1].type == X.X86_OP_MEM:
                sx = f"Y0_LD(y0_xmm,{self.addr(ops[1], insn)})" if ops[1].size == 16 else None
                if sx is None:
                    emit(f"{{y0_xmm _b;_b.q[0]=0;_b.q[1]=0;memcpy(&_b,(void*){self.addr(ops[1], insn)},{ops[1].size});")
                else:
                    emit(f"{{y0_xmm _b={sx};")
            else:
                emit(f"{{y0_xmm _b=c->xmm[{XMM[ops[1].reg]}];")
            di = XMM[ops[0].reg]
            emit(f"c->xmm[{di}]=y0_{m}(_b);}}")
            return out
        if m == "pshufb":
            sx = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            emit(f"{{y0_xmm _a=c->xmm[{di}],_b={sx},_r;")
            for i in range(16):
                emit(f"_r.b[{i}]=(_b.b[{i}]&0x80)?0:_a.b[_b.b[{i}]&15];")
            emit(f"c->xmm[{di}]=_r;}}")
            return out
        if m == "palignr":
            sx = ld_xmm_or_mem(ops[1])
            di = XMM[ops[0].reg]
            imm = ops[2].imm
            if imm >= 32:
                emit(f"c->xmm[{di}].q[0]=0;c->xmm[{di}].q[1]=0;")
            elif imm >= 16:
                emit(f"{{y0_xmm _a=c->xmm[{di}];c->xmm[{di}]=y0_x8(vextq_u8(y0_v8(_a),vdupq_n_u8(0),{imm - 16}));}}")
            else:
                emit(f"{{y0_xmm _a=c->xmm[{di}],_b={sx};c->xmm[{di}]=y0_x8(vextq_u8(y0_v8(_b),y0_v8(_a),{imm}));}}")
            return out
        if m in ("movhlps", "movlhps"):
            di, si = XMM[ops[0].reg], XMM[ops[1].reg]
            if m == "movhlps":
                emit(f"c->xmm[{di}].q[0]=c->xmm[{si}].q[1];")
            else:
                emit(f"c->xmm[{di}].q[1]=c->xmm[{si}].q[0];")
            return out
        raise Unsupported(m)
