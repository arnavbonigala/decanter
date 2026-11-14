import capstone
from capstone import x86_const as X

from lift import Lifter, Unsupported, CC

CFLOW = set(["jmp", "je", "jne", "jz", "jnz", "ja", "jae", "jb", "jbe", "jg", "jge",
             "jl", "jle", "js", "jns", "jo", "jno", "jp", "jnp", "jcxz", "jecxz", "jrcxz"])
JCC = {"je": "e", "jz": "e", "jne": "ne", "jnz": "ne", "ja": "a", "jae": "ae", "jb": "b",
       "jbe": "be", "jg": "g", "jge": "ge", "jl": "l", "jle": "le", "js": "s", "jns": "ns",
       "jo": "o", "jno": "no", "jp": "p", "jnp": "np"}
REP_STR = {"movsb": 1, "movsw": 2, "movsd": 4, "movsq": 8, "stosb": 1, "stosw": 2,
           "stosd": 4, "stosq": 8, "lodsb": 1, "lodsw": 2, "lodsd": 4, "lodsq": 8,
           "cmpsb": 1, "cmpsw": 2, "cmpsd": 4, "cmpsq": 8, "scasb": 1, "scasw": 2,
           "scasd": 4, "scasq": 8}


class FnLifter:
    def __init__(self, img):
        self.img = img
        self.lift = Lifter(img)
        self.md = self.lift.md

    def disasm_range(self, b, e):
        code = self.img.code(self.img.base + b, e - b)
        base = self.img.base + b
        out = []
        off = 0
        while off < len(code):
            got = list(self.md.disasm(code[off:], base + off, count=1))
            if not got:
                raise Unsupported(f"undecodable @0x{base + off:x}")
            i = got[0]
            out.append(i)
            off += i.size
        return out

    def str_op(self, insn):
        m = insn.mnemonic
        for pre in ("rep ", "repe ", "repz ", "repne ", "repnz ", "lock "):
            if m.startswith(pre):
                m = m[len(pre):]
                break
        rep = ""
        for p in insn.prefix:
            if p == 0xF3:
                rep = "rep"
            if p == 0xF2:
                rep = "repne"
        return m, rep

    def lift_string(self, insn, w, rep):
        m = insn.mnemonic
        out = []
        emit = out.append
        ut = {1: "uint8_t", 2: "uint16_t", 4: "uint32_t", 8: "uint64_t"}[w]
        step = f"(c->rflags&Y0_DF?-{w}:{w})"
        body = []
        if m.startswith("movs"):
            body.append(f"Y0_ST({ut},c->rdi,Y0_LD({ut},c->rsi));c->rsi+={step};c->rdi+={step};")
        elif m.startswith("stos"):
            areg = {1: "(c->rax&0xff)", 2: "(c->rax&0xffff)", 4: "(c->rax&0xffffffff)", 8: "c->rax"}[w]
            body.append(f"Y0_ST({ut},c->rdi,{areg});c->rdi+={step};")
        elif m.startswith("lods"):
            body.append(f"{{{ut} _v=Y0_LD({ut},c->rsi);c->rsi+={step};")
            body.append(self.lift.wr_reg({1: X.X86_REG_AL, 2: X.X86_REG_AX, 4: X.X86_REG_EAX, 8: X.X86_REG_RAX}[w], "_v"))
            body.append("}")
        elif m.startswith("scas") or m.startswith("cmps"):
            raise Unsupported(f"string {m} (flags/rep)")
        bodys = "".join(body)
        if rep:
            emit(f"while(c->rcx){{{bodys}c->rcx--;}}")
        else:
            emit(bodys)
        return out

    def rd_decode(self, start, text_lo, text_hi, known_starts, budget=20000):
        seen = {}
        work = [start]
        while work:
            a = work.pop()
            while a in range(text_lo, text_hi) and a not in seen and len(seen) < budget:
                rva = a - self.img.base
                if a != start and rva in known_starts:
                    break
                got = list(self.md.disasm(self.img.code(a, 16), a, count=1))
                if not got:
                    break
                i = got[0]
                seen[a] = i
                mn = i.mnemonic
                if mn in ("ret", "retn", "int3", "ud2", "jmp") and not (mn == "jmp" and i.operands and i.operands[0].type == X.X86_OP_IMM):
                    break
                if mn in CFLOW and i.operands and i.operands[0].type == X.X86_OP_IMM:
                    t = i.operands[0].imm
                    if text_lo <= t < text_hi and (t - self.img.base) not in known_starts:
                        work.append(t)
                    if mn == "jmp":
                        break
                a += i.size
        return [seen[k] for k in sorted(seen)], set(seen)

    def lift_synthetic(self, start_rva, known_starts, name=None):
        text_lo = self.img.base + self.img.text[1]
        text_hi = text_lo + self.img.text[2]
        insns, addrs = self.rd_decode(self.img.base + start_rva, text_lo, text_hi, known_starts)
        if not insns:
            return None
        return self._emit(name or f"f_{start_rva:x}", insns, addrs, known_starts)

    def lift_function(self, func, name=None, known_starts=None):
        ranges = [(func["start"], func["end"])] + func.get("chunks", [])
        start = func["start"]
        name = name or f"f_{start:x}"
        insns = []
        addrs = set()
        for b, e in ranges:
            for i in self.disasm_range(b, e):
                insns.append(i)
                addrs.add(i.address)
        return self._emit(name, insns, addrs, known_starts)

    def _emit(self, name, insns, addrs, known_starts):
        targets = set()
        for i in insns:
            if i.mnemonic in CFLOW and i.operands and i.operands[0].type == X.X86_OP_IMM:
                targets.add(i.operands[0].imm)
        lines = [f"void {name}(y0_ctx* c){{"]
        unsupported = []
        base = self.img.base
        for idx, i in enumerate(insns):
            if i.address in targets:
                lines.append(f"L_{i.address:x}:;")
            m = i.mnemonic
            try:
                if m in CFLOW:
                    op = i.operands[0]
                    if op.type != X.X86_OP_IMM:
                        if m == "jmp":
                            tgt = self.lift.addr(op, i) if op.type == X.X86_OP_MEM else self.lift.rd_reg(op.reg)
                            lines.append(f"y0_dispatch(c,{tgt});return;")
                            continue
                        raise Unsupported(f"indirect {m}")
                    tgt = op.imm
                    if m == "jmp":
                        if tgt in addrs:
                            lines.append(f"goto L_{tgt:x};")
                        else:
                            lines.append(f"c->rsp-=8;Y0_ST(uint64_t,c->rsp,0x{i.address + i.size:x}ULL);y0_dispatch(c,0x{tgt:x}ULL);c->rsp+=8;return;")
                        continue
                    if m in ("jrcxz", "jecxz", "jcxz"):
                        reg = {"jrcxz": "c->rcx", "jecxz": "(c->rcx&0xffffffff)", "jcxz": "(c->rcx&0xffff)"}[m]
                        lines.append(f"if(!({reg})){{goto L_{tgt:x};}}")
                        continue
                    cc = JCC[m]
                    if tgt in addrs:
                        lines.append(f"{{uint64_t F=c->rflags;if({CC[cc]})goto L_{tgt:x};}}")
                    else:
                        lines.append(f"{{uint64_t F=c->rflags;if({CC[cc]}){{c->rsp-=8;Y0_ST(uint64_t,c->rsp,0x{i.address + i.size:x}ULL);y0_dispatch(c,0x{tgt:x}ULL);c->rsp+=8;return;}}}}")
                    continue
                if m == "call":
                    op = i.operands[0]
                    ret = i.address + i.size
                    lines.append(f"c->rsp-=8;Y0_ST(uint64_t,c->rsp,0x{ret:x}ULL);")
                    if op.type == X.X86_OP_IMM:
                        trva = op.imm - base
                        if known_starts is None or trva in known_starts:
                            lines.append(f"f_{trva:x}(c);")
                        else:
                            lines.append(f"y0_dispatch(c,0x{op.imm:x}ULL);")
                    elif op.type == X.X86_OP_REG:
                        lines.append(f"y0_dispatch(c,{self.lift.rd_reg(op.reg)});")
                    else:
                        lines.append(f"y0_dispatch(c,Y0_LD(uint64_t,{self.lift.addr(op, i)}));")
                    continue
                base_m, rep = self.str_op(i)
                if base_m in REP_STR and len(i.operands) == 0 and (base_m.startswith("movs") or base_m.startswith("stos") or base_m.startswith("lods")):
                    for ln in self.lift_string(i, REP_STR[base_m], rep):
                        lines.append(ln)
                    continue
                for ln in self.lift.lift_insn(i, targets):
                    lines.append(ln)
            except Unsupported as ex:
                unsupported.append((i.address, m, ex.what))
                lines.append(f"y0_trap(c,0x{i.address:x}ULL,\"unsupported:{m}\");return;")
        lines.append("}")
        return "\n".join(lines), unsupported, len(insns)

    def can_lift(self, func):
        try:
            _, uns, n = self.lift_function(func)
            return len(uns) == 0, n, uns
        except Unsupported as ex:
            return False, 0, [("?", "?", ex.what)]
        except Exception as ex:
            return False, 0, [("?", "?", str(ex))]
