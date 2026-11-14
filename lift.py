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


class Unsupported(Exception):
    def __init__(self, what):
        super().__init__(what)
        self.what = what


class Lifter:
    def __init__(self, img):
        self.img = img
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        self.md.detail = True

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
        if m.base == X.X86_REG_RIP:
            parts.append(f"0x{insn.address + insn.size + m.disp:x}ULL")
        else:
            if m.base:
                parts.append(f"c->{R64[m.base]}" if m.base in R64 else self.rd_reg(m.base))
            if m.index:
                parts.append(f"({self.rd_reg(m.index)}*{m.scale})")
            if m.disp or not parts:
                parts.append(f"(int64_t){m.disp}")
        if m.segment == X.X86_REG_GS:
            parts.append("c->gs_base")
        elif m.segment == X.X86_REG_FS:
            parts.append("c->fs_base")
        return "(" + "+".join(parts) + ")"

    def rd(self, op, insn, sz=None):
        if op.type == X.X86_OP_REG:
            if op.reg in XMM:
                raise Unsupported("xmm as gpr read")
            return self.rd_reg(op.reg)
        if op.type == X.X86_OP_IMM:
            return f"0x{op.imm & 0xffffffffffffffff:x}ULL"
        if op.type == X.X86_OP_MEM:
            sz = sz or op.size
            return f"Y0_LD({UT[sz]},{self.addr(op, insn)})"
        raise Unsupported("rd operand")

    def wr(self, op, insn, expr, sz=None):
        if op.type == X.X86_OP_REG:
            return self.wr_reg(op.reg, expr)
        if op.type == X.X86_OP_MEM:
            sz = sz or op.size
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

    def flags_logic(self, res, sz):
        return (f"c->rflags=(c->rflags&~(Y0_CF|Y0_OF|Y0_ZF|Y0_SF|Y0_PF|Y0_AF));"
                f"{{uint64_t _r=({res})&{MASK[sz]};"
                f"if(!_r)c->rflags|=Y0_ZF;"
                f"if(_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;"
                f"if(y0_pf(_r))c->rflags|=Y0_PF;}}")

    def flags_add(self, a, b, sz, carry=None):
        c0 = "0" if carry is None else carry
        return (f"{{uint64_t _a=({a})&{MASK[sz]},_b=({b})&{MASK[sz]},_c={c0};"
                f"__uint128_t _w=(__uint128_t)_a+_b+_c;uint64_t _r=(uint64_t)_w&{MASK[sz]};"
                f"c->rflags&=~(Y0_CF|Y0_OF|Y0_ZF|Y0_SF|Y0_PF|Y0_AF);"
                f"if((_w>>{sz * 8})&1)c->rflags|=Y0_CF;"
                f"if(((_a^_r)&(_b^_r))>>{sz * 8 - 1}&1)c->rflags|=Y0_OF;"
                f"if(((_a^_b^_r)>>4)&1)c->rflags|=Y0_AF;"
                f"if(!_r)c->rflags|=Y0_ZF;if(_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;"
                f"if(y0_pf(_r))c->rflags|=Y0_PF;}}")

    def flags_sub(self, a, b, sz, borrow=None, cmp_only=False):
        c0 = "0" if borrow is None else borrow
        return (f"{{uint64_t _a=({a})&{MASK[sz]},_b=({b})&{MASK[sz]},_c={c0};"
                f"__uint128_t _w=(__uint128_t)_a-_b-_c;uint64_t _r=(uint64_t)_w&{MASK[sz]};"
                f"c->rflags&=~(Y0_CF|Y0_OF|Y0_ZF|Y0_SF|Y0_PF|Y0_AF);"
                f"if((_w>>{sz * 8})&1)c->rflags|=Y0_CF;"
                f"if(((_a^_b)&(_a^_r))>>{sz * 8 - 1}&1)c->rflags|=Y0_OF;"
                f"if(((_a^_b^_r)>>4)&1)c->rflags|=Y0_AF;"
                f"if(!_r)c->rflags|=Y0_ZF;if(_r>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;"
                f"if(y0_pf(_r))c->rflags|=Y0_PF;}}")

    def lift_insn(self, insn, local_labels):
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
                 "prefetcht1", "prefetcht2", "prefetchw", "sfence", "lfence", "mfence"):
            return [";"]
        if m == "cld":
            return ["c->rflags&=~Y0_DF;"]
        if m == "std":
            return ["c->rflags|=Y0_DF;"]
        if m == "stc":
            return ["c->rflags|=Y0_CF;"]
        if m == "clc":
            return ["c->rflags&=~Y0_CF;"]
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
                emit(self.flags_add(a, b, sz, carry="(c->rflags&Y0_CF?1:0)"))
                dst_store(f"({a})+({b})+(c->rflags&Y0_CF?1:0)", sz)
            elif m == "sub":
                emit(self.flags_sub(a, b, sz))
                dst_store(f"({a})-({b})", sz)
            elif m == "sbb":
                emit(self.flags_sub(a, b, sz, borrow="(c->rflags&Y0_CF?1:0)"))
                dst_store(f"({a})-({b})-(c->rflags&Y0_CF?1:0)", sz)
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
            emit(f"{{uint64_t _cf=c->rflags&Y0_CF;")
            emit(self.flags_add(a, "1", sz) if m == "inc" else self.flags_sub(a, "1", sz))
            emit("c->rflags=(c->rflags&~Y0_CF)|_cf;}")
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
            a = self.rd(ops[0], insn, sz)
            cnt = self.rd(ops[1], insn) if len(ops) > 1 else "1"
            cmask = 63 if sz == 8 else 31
            if m in ("shl", "sal"):
                expr = f"(({a})<<_n)"
                cf = f"((({a})>>({sz * 8}-_n))&1)"
            elif m == "shr":
                expr = f"(({a})>>_n)"
                cf = f"((({a})>>(_n-1))&1)"
            else:
                expr = f"((uint64_t)((({ST[sz]})({a}))>>_n))"
                cf = f"((({ST[sz]})({a})>>(_n-1))&1)"
            emit(f"{{unsigned _n=({cnt})&{cmask};if(_n){{")
            emit(f"uint64_t _res=({expr})&{MASK[sz]};")
            emit(f"c->rflags&=~(Y0_CF|Y0_ZF|Y0_SF|Y0_PF);")
            emit(f"if({cf})c->rflags|=Y0_CF;")
            emit(f"if(!_res)c->rflags|=Y0_ZF;if(_res>>{sz * 8 - 1}&1)c->rflags|=Y0_SF;if(y0_pf(_res))c->rflags|=Y0_PF;")
            emit(self.wr(ops[0], insn, "_res", sz))
            emit("}}")
            return out
        if m in ("rol", "ror"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            cnt = self.rd(ops[1], insn) if len(ops) > 1 else "1"
            w = sz * 8
            if m == "rol":
                expr = f"((_v<<_n)|(_v>>({w}-_n)))"
            else:
                expr = f"((_v>>_n)|(_v<<({w}-_n)))"
            emit(f"{{unsigned _n=({cnt})&{w - 1};if(_n){{uint64_t _v=({a})&{MASK[sz]};uint64_t _res={expr}&{MASK[sz]};")
            emit(self.wr(ops[0], insn, "_res", sz))
            emit("}}")
            return out
        if m == "imul":
            sz = self.opsz(ops[0])
            if len(ops) == 1:
                a = f"({ST[sz]})(c->rax&{MASK[sz]})"
                b = f"({ST[sz]})({self.rd(ops[0], insn, sz)})"
                if sz == 1:
                    emit(f"c->rax=(c->rax&~0xffffULL)|((uint16_t)((int16_t)({a})*(int16_t)({b})));")
                else:
                    emit(f"{{__int128 _p=(__int128)({a})*({b});")
                    emit(self.wr_reg(R64[X.X86_REG_RAX] and {4: X.X86_REG_EAX, 8: X.X86_REG_RAX, 2: X.X86_REG_AX}[sz], f"(uint64_t)_p"))
                    hreg = {2: X.X86_REG_DX, 4: X.X86_REG_EDX, 8: X.X86_REG_RDX}[sz]
                    emit(self.wr_reg(hreg, f"(uint64_t)(_p>>{sz * 8})"))
                    emit("}")
                return out
            a = f"({ST[sz]})({self.rd(ops[-2], insn, sz)})"
            b = f"({ST[sz]})({self.rd(ops[-1], insn, sz)})"
            dst_store(f"({a})*({b})", sz)
            return out
        if m == "mul":
            sz = self.opsz(ops[0])
            a = f"(c->rax&{MASK[sz]})"
            b = self.rd(ops[0], insn, sz)
            if sz == 1:
                emit(f"c->rax=(c->rax&~0xffffULL)|((uint16_t)(({a})*({b})));")
            else:
                emit(f"{{__uint128_t _p=(__uint128_t)({a})*({b});")
                emit(self.wr_reg({2: X.X86_REG_AX, 4: X.X86_REG_EAX, 8: X.X86_REG_RAX}[sz], "(uint64_t)_p"))
                emit(self.wr_reg({2: X.X86_REG_DX, 4: X.X86_REG_EDX, 8: X.X86_REG_RDX}[sz], f"(uint64_t)(_p>>{sz * 8})"))
                emit("}")
            return out
        if m in ("div", "idiv"):
            sz = self.opsz(ops[0])
            d = self.rd(ops[0], insn, sz)
            if sz == 1:
                raise Unsupported("div8")
            lo = {2: "(c->rax&0xffff)", 4: "(c->rax&0xffffffff)", 8: "c->rax"}[sz]
            hi = {2: "(c->rdx&0xffff)", 4: "(c->rdx&0xffffffff)", 8: "c->rdx"}[sz]
            if m == "div":
                num = f"(((__uint128_t){hi}<<{sz * 8})|{lo})"
                emit(f"{{__uint128_t _n={num};uint64_t _d=({d})&{MASK[sz]};if(!_d)y0_trap(c,0x{insn.address:x}ULL,\"#DE\");")
                emit(f"uint64_t _q=(uint64_t)(_n/_d),_r=(uint64_t)(_n%_d);")
            else:
                num = f"(((__int128){hi}<<{sz * 8})|{lo})"
                emit(f"{{__int128 _n={num};int64_t _d=({ST[sz]})({d});if(!_d)y0_trap(c,0x{insn.address:x}ULL,\"#DE\");")
                emit(f"uint64_t _q=(uint64_t)(int64_t)(_n/_d),_r=(uint64_t)(int64_t)(_n%_d);")
            emit(self.wr_reg({2: X.X86_REG_AX, 4: X.X86_REG_EAX, 8: X.X86_REG_RAX}[sz], "_q"))
            emit(self.wr_reg({2: X.X86_REG_DX, 4: X.X86_REG_EDX, 8: X.X86_REG_RDX}[sz], "_r"))
            emit("}")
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
            emit(f"c->rsp-=8;Y0_ST(uint64_t,c->rsp,{self.rd(ops[0], insn, 8)});")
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
        if m in ("bt", "btr", "bts", "btc"):
            sz = self.opsz(ops[0])
            a = self.rd(ops[0], insn, sz)
            b = self.rd(ops[1], insn)
            emit(f"{{unsigned _bi=({b})&{sz * 8 - 1};uint64_t _v=({a});")
            emit(f"c->rflags=(c->rflags&~Y0_CF)|(((_v>>_bi)&1)?Y0_CF:0);")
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
        return self.lift_sse(insn, local_labels)

    def lift_sse(self, insn, local_labels):
        m = insn.mnemonic
        ops = insn.operands
        out = []
        emit = out.append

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

        if m in ("movaps", "movapd", "movups", "movupd", "movdqa", "movdqu"):
            d, s = ops[0], ops[1]
            if d.type == X.X86_OP_REG and d.reg in XMM and s.type == X.X86_OP_REG and s.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}]=c->xmm[{XMM[s.reg]}];")
            elif d.type == X.X86_OP_REG and d.reg in XMM:
                emit(f"c->xmm[{XMM[d.reg]}]=Y0_LD(y0_xmm,{self.addr(s, insn)});")
            else:
                emit(f"Y0_ST(y0_xmm,{self.addr(d, insn)},c->xmm[{XMM[s.reg]}]);")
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
            lane, n, fn = packed[m]
            u = "d" if lane == "f" else "q"
            s = ld_xmm_or_mem(ops[1])
            emit(f"{{y0_xmm _b={s},_d=c->xmm[{XMM[ops[0].reg]}];")
            for i in range(n):
                emit(f"c->xmm[{XMM[ops[0].reg]}].{u}[{i}]={fn}(_d.{u}[{i}],_b.{u}[{i}]);")
            emit("}")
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
        if m in ("sqrtps", "rsqrtps", "rcpps"):
            fn = {"sqrtps": "y0_sqrt32", "rsqrtps": "y0_rsqrt32", "rcpps": "y0_rcp32"}[m]
            s = ld_xmm_or_mem(ops[1])
            emit(f"{{y0_xmm _b={s};")
            for i in range(4):
                emit(f"c->xmm[{XMM[ops[0].reg]}].d[{i}]={fn}(_b.d[{i}]);")
            emit("}")
            return out
        if m in ("xorps", "xorpd", "pxor", "andps", "andpd", "pand", "orps", "orpd", "por", "andnps", "pandn"):
            op = "^" if m in ("xorps", "xorpd", "pxor") else "&" if m in ("andps", "andpd", "pand") else "|" if m in ("orps", "orpd", "por") else "andn"
            s = ld_xmm_or_mem(ops[1])
            emit(f"{{y0_xmm _b={s},_a=c->xmm[{XMM[ops[0].reg]}];")
            if op == "andn":
                emit(f"c->xmm[{XMM[ops[0].reg]}].q[0]=(~_a.q[0])&_b.q[0];c->xmm[{XMM[ops[0].reg]}].q[1]=(~_a.q[1])&_b.q[1];")
            else:
                emit(f"c->xmm[{XMM[ops[0].reg]}].q[0]=_a.q[0]{op}_b.q[0];c->xmm[{XMM[ops[0].reg]}].q[1]=_a.q[1]{op}_b.q[1];")
            emit("}")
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
            emit(f"else if({cmp}(_a,_b,0))c->rflags|=Y0_ZF;}}")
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
            s = ld_xmm_or_mem(ops[1])
            emit(f"{{y0_xmm _b={s};")
            for i in range(4):
                if m == "cvtdq2ps":
                    emit(f"c->xmm[{XMM[ops[0].reg]}].d[{i}]=y0_u32((float)_b.sd[{i}]);")
                elif m == "cvttps2dq":
                    emit(f"c->xmm[{XMM[ops[0].reg]}].sd[{i}]=y0_cvtt32_f32(_b.d[{i}]);")
                else:
                    emit(f"c->xmm[{XMM[ops[0].reg]}].sd[{i}]=y0_cvt32_f32(_b.d[{i}]);")
            emit("}")
            return out
        if m == "shufps":
            s = ld_xmm_or_mem(ops[1])
            imm = ops[2].imm
            emit(f"{{y0_xmm _a=c->xmm[{XMM[ops[0].reg]}],_b={s},_r;")
            emit(f"_r.d[0]=_a.d[{imm & 3}];_r.d[1]=_a.d[{(imm >> 2) & 3}];_r.d[2]=_b.d[{(imm >> 4) & 3}];_r.d[3]=_b.d[{(imm >> 6) & 3}];")
            emit(f"c->xmm[{XMM[ops[0].reg]}]=_r;}}")
            return out
        if m == "pshufd":
            s = ld_xmm_or_mem(ops[1])
            imm = ops[2].imm
            emit(f"{{y0_xmm _b={s},_r;")
            for i in range(4):
                emit(f"_r.d[{i}]=_b.d[{(imm >> (2 * i)) & 3}];")
            emit(f"c->xmm[{XMM[ops[0].reg]}]=_r;}}")
            return out
        if m in ("unpcklps", "unpckhps"):
            s = ld_xmm_or_mem(ops[1])
            base = 0 if m == "unpcklps" else 2
            emit(f"{{y0_xmm _a=c->xmm[{XMM[ops[0].reg]}],_b={s},_r;")
            emit(f"_r.d[0]=_a.d[{base}];_r.d[1]=_b.d[{base}];_r.d[2]=_a.d[{base + 1}];_r.d[3]=_b.d[{base + 1}];")
            emit(f"c->xmm[{XMM[ops[0].reg]}]=_r;}}")
            return out
        if m in ("unpcklpd", "unpckhpd", "punpcklqdq", "punpckhqdq"):
            s = ld_xmm_or_mem(ops[1])
            hi = m in ("unpckhpd", "punpckhqdq")
            emit(f"{{y0_xmm _a=c->xmm[{XMM[ops[0].reg]}],_b={s},_r;")
            emit(f"_r.q[0]=_a.q[{1 if hi else 0}];_r.q[1]=_b.q[{1 if hi else 0}];")
            emit(f"c->xmm[{XMM[ops[0].reg]}]=_r;}}")
            return out
        if m == "movmskps":
            emit(f"{{y0_xmm _a=c->xmm[{XMM[ops[1].reg]}];uint32_t _r=((_a.d[0]>>31)&1)|((_a.d[1]>>31)&1)<<1|((_a.d[2]>>31)&1)<<2|((_a.d[3]>>31)&1)<<3;")
            emit(self.wr(ops[0], insn, "_r", self.opsz(ops[0])))
            emit("}")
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
        raise Unsupported(m)
