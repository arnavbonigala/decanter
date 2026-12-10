import bisect
import os
import re
import struct

import capstone
from capstone import x86_const as X

from lift import Lifter, Unsupported, CC, R64

CFLOW = set(["loop", "loope", "loopne", "jmp", "je", "jne", "jz", "jnz", "ja", "jae", "jb", "jbe", "jg", "jge",
             "jl", "jle", "js", "jns", "jo", "jno", "jp", "jnp", "jcxz", "jecxz", "jrcxz"])
TERM = {"ret", "retn", "retf", "jmp", "ud2", "int3", "hlt", "iretd", "iretq"}
JCC = {"je": "e", "jz": "e", "jne": "ne", "jnz": "ne", "ja": "a", "jae": "ae", "jb": "b",
       "jbe": "be", "jg": "g", "jge": "ge", "jl": "l", "jle": "le", "js": "s", "jns": "ns",
       "jo": "o", "jno": "no", "jp": "p", "jnp": "np"}
REP_STR = {"movsb": 1, "movsw": 2, "movsd": 4, "movsq": 8, "stosb": 1, "stosw": 2,
           "stosd": 4, "stosq": 8, "lodsb": 1, "lodsw": 2, "lodsd": 4, "lodsq": 8,
           "cmpsb": 1, "cmpsw": 2, "cmpsd": 4, "cmpsq": 8, "scasb": 1, "scasw": 2,
           "scasd": 4, "scasq": 8}



GREGS = ("rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15", "rflags", "fundef")
SYNC_CALL = re.compile(r"\b(f_[0-9a-f]+|y0_dispatch|Y0_DISPATCH|y0_trap|y0_fault|y0_cpuid)\(c[,)][^;]*;")
STACK_ACC = re.compile(r"Y0_(LD|ST)\((\w+),(\(?)c->rsp\b")
PLAIN_MARK = re.compile(r"Y0_(LD|ST)\((\w+),\(@P@")
KEEP_CALL = frozenset(("rsp", "rbx", "rbp", "rsi", "rdi", "r12", "r13", "r14", "r15"))
ASSIGN = r"\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=|\+\+|--)"


CALL_TAIL = re.compile(SYNC_CALL.pattern + r"(@@RET@@)?")
NONVOL = ("rbx", "rbp", "rsi", "rdi", "r12", "r13", "r14", "r15")
CALL_SPILL = ("rax", "rcx", "rdx", "r8", "r9", "rsp") + NONVOL
VOLATILE_RELOAD = ("rcx", "rdx", "r8", "r9", "r10", "r11")
XMM_ARG = (0, 1, 2, 3)


def live_after(t, pos, g):
    lines = t[pos:].split("\n")
    pat = rf"\b_g_{g}\b"
    for k, ln in enumerate(lines):
        if re.search(pat, ln):
            return not (k > 0 and ln.startswith(f"_g_{g}=") and len(re.findall(pat, ln)) == 1)
        if "goto" in ln or "return" in ln or "@@RET@@" in ln or "switch" in ln or ln.startswith("L_") or SYNC_CALL.search(ln):
            return True
        if k > 0 and ln.count("{") != ln.count("}"):
            return True
    return True


def promote_regs(body, abi=False, custom=()):
    lines = body.split("\n")
    head, inner, tail = lines[0], "\n".join(lines[1:-1]), lines[-1]
    if not head.endswith("{") or tail != "}":
        return body
    t = re.sub(r"c->(rax|rcx|rdx|rbx|rsp|rbp|rsi|rdi|r8|r9|r10|r11|r12|r13|r14|r15|rflags|fundef)\b", r"_g_\1", inner)
    probe = SYNC_CALL.sub("", t)
    probe = re.sub(r"(Y0_RETCHECK|y0_rdtsc|y0_set_mxcsr)\(c[,)]", "", probe)
    if re.search(r"(?<![\w>.])c(?![\w])(?!->)", probe):
        return body
    used = [g for g in GREGS if re.search(rf"\b_g_{g}\b", t)]
    usedx = sorted(set(int(n) for n in re.findall(r"\b_x_(\d+)\b", t)))
    mod = [g for g in used if re.search(rf"(?:\b_g_{g}{ASSIGN}|(?:\+\+|--)_g_{g}\b)", t)]
    modx = [n for n in usedx if re.search(rf"\b_x_{n}(?:\.\w+\[[^\]]*\])?{ASSIGN}", t)]
    if not used and not usedx:
        return body
    spill = "".join(f"c->{g}=_g_{g};" for g in mod) + "".join(f"c->xmm[{n}]=_x_{n};" for n in modx)
    reload = "".join(f"_g_{g}=c->{g};" for g in used) + "".join(f"_x_{n}=c->xmm[{n}];" for n in usedx)
    full_ret = "{" + spill + "return;}"
    if not abi:
        t = re.sub(r"\breturn;", full_ret, t)
        t = SYNC_CALL.sub(lambda m: "{" + spill + m.group(0) + reload + "}", t)
    else:
        t = re.sub(r"\breturn;", "@@RET@@", t)

        def call(m):
            txt = m.group(0)
            if m.group(2):
                return "{" + spill + txt[:-len("@@RET@@")] + "return;}"
            if m.group(1) in ("y0_trap", "y0_fault", "y0_cpuid") or m.group(1) in custom:
                return "{" + spill + txt + reload + "}"
            late = [g for g in VOLATILE_RELOAD if g in used and live_after(m.string, m.end(), g)]
            sp = "".join(f"c->{g}=_g_{g};" for g in mod if g in CALL_SPILL or g in late)
            sp += "".join(f"c->xmm[{n}]=_x_{n};" for n in modx if n in XMM_ARG or n >= 6)
            rl = "".join(f"_g_{g}=c->{g};" for g in used if g in ("rax", "rsp") or g in late)
            rl += "".join(f"_x_{n}=c->xmm[{n}];" for n in usedx if n < 6)
            return "{" + sp + txt + rl + "}"

        t = CALL_TAIL.sub(call, t)
        t = t.replace("@@RET@@", full_ret)
    decl = "".join(f"{'uint32_t' if g == 'fundef' else 'uint64_t'} _g_{g}=c->{g};" for g in used) + "".join(f"y0_xmm _x_{n}=c->xmm[{n}];" for n in usedx)
    return "\n".join([head, decl, t, spill, tail])


class FnLifter:
    def __init__(self, img):
        self.img = img
        self.lift = Lifter(img)
        self.abi_flags = False
        self.abi_calls = False
        self.promote = True
        self.stack_plain = True
        self.icache = True
        self.private_mem = not os.environ.get('Y0_NOPM')
        self.flag_global = not os.environ.get('Y0_NOFG')
        self.addr_taken = None
        self.md = self.lift.md

    def disasm_range(self, b, e):
        code = self.img.code(self.img.base + b, e - b)
        base = self.img.base + b
        out = []
        off = 0
        while off < len(code):
            got = list(self.md.disasm(code[off:], base + off, count=1))
            if not got:
                off += 1
                continue
            i = self.strip_hint(got[0])
            out.append(i)
            off += i.size
        return out

    @staticmethod
    def strip_hint(i):
        m = i._raw.mnemonic
        for p in (b"bnd ", b"notrack "):
            if m.startswith(p):
                i._raw.mnemonic = m[len(p):]
        return i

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
        m = self.str_op(insn)[0]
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
            areg = {1: "(c->rax&0xff)", 2: "(c->rax&0xffff)", 4: "(c->rax&0xffffffff)", 8: "c->rax"}[w]
            if m.startswith("scas"):
                body.append(self.lift.flags_sub(areg, f"Y0_LD({ut},c->rdi)", w) + f"c->rdi+={step};")
            else:
                body.append(self.lift.flags_sub(f"Y0_LD({ut},c->rsi)", f"Y0_LD({ut},c->rdi)", w) + f"c->rsi+={step};c->rdi+={step};")
            bodys = "".join(body)
            if rep:
                stop = "if(!(c->rflags&Y0_ZF))break;" if rep == "rep" else "if(c->rflags&Y0_ZF)break;"
                emit(f"while(c->rcx){{{bodys}c->rcx--;{stop}}}")
            else:
                emit(bodys)
            return out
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
                i = self.strip_hint(got[0])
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

    def canon(self, r):
        n = self.md.reg_name(r)
        if n[0] == "e":
            return "r" + n[1:]
        return n.rstrip("dwb") if n.startswith("r") and n[1:2].isdigit() else n

    def owner_of(self, va):
        if not hasattr(self, "_rng"):
            import bisect
            self._bisect = bisect
            funcs, _, _ = self.img.functions()
            rng = []
            for f in funcs:
                for b, e in [(f["start"], f["end"])] + f.get("chunks", []):
                    rng.append((b, e, f["start"]))
            rng.sort()
            self._rng = rng
            self._rng_lo = [r[0] for r in rng]
        rva = va - self.img.base
        k = self._bisect.bisect_right(self._rng_lo, rva) - 1
        if k >= 0 and self._rng[k][0] <= rva < self._rng[k][1]:
            return self._rng[k][2]
        return None

    def custom_conv(self, rva, known_starts, seen=None):
        memo = self.__dict__.setdefault("_cconv", {})
        if rva in memo:
            return memo[rva]
        if not hasattr(self, "_pstarts"):
            self._pstarts = set(f["start"] for f in self.img.functions()[0])
        if rva in self._pstarts:
            return False
        seen = seen if seen is not None else set()
        if rva in seen:
            return False
        seen.add(rva)
        text_lo = self.img.base + self.img.text[1]
        insns, _ = self.rd_decode(self.img.base + rva, text_lo, text_lo + self.img.text[2], known_starts or set())
        bad, wr = False, set()
        for i in insns:
            m = i.mnemonic.split(" ")[-1]
            if m == "call":
                bad = True
                break
            if m == "jmp" and i.operands and i.operands[0].type == X.X86_OP_IMM:
                t = i.operands[0].imm - self.img.base
                if known_starts and t in known_starts and t != rva and self.custom_conv(t, known_starts, seen):
                    bad = True
                    break
            try:
                rd, w = i.regs_access()
            except Exception:
                continue
            ops = i.operands
            if m in ("xor", "sub") and len(ops) == 2 and ops[0].type == ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
                rd = ()
            rd = {g[0] for g in map(self.lift.gpr, rd) if g}
            w = {g[0] for g in map(self.lift.gpr, w) if g}
            if (rd & {"r10", "r11"}) - wr or w & set(NONVOL):
                bad = True
                break
            wr |= w
        memo[rva] = bad
        return bad

    def ptr_jump(self, insns, i):
        op = i.operands[0]
        if op.type == X.X86_OP_MEM:
            return op.size == 8
        r = self.canon(op.reg)
        k = insns.index(i)
        for p in reversed(insns[max(0, k - 16):k]):
            if p.mnemonic == "call":
                return False
            if not any(self.canon(w) == r for w in p.regs_access()[1]):
                continue
            if p.mnemonic == "mov" and len(p.operands) == 2 and p.operands[0].type == X.X86_OP_REG and p.operands[0].size == 8:
                src = p.operands[1]
                if src.type == X.X86_OP_MEM:
                    return True
                if src.type == X.X86_OP_REG:
                    r = self.canon(src.reg)
                    continue
            return False
        return False

    def jt_targets(self, insns, lo, hi, owner=None):
        out = set()
        self._jt = {}
        self._jt_cand = set()
        self._jt_all = set()
        self._jt_scan = {}
        base = self.img.base
        dt = {i.operands[0].imm for i in insns if i.mnemonic in CFLOW and i.operands and i.operands[0].type == X.X86_OP_IMM}
        spans = sorted((i.address, i.address + i.size) for i in insns)
        starts = [a for a, _ in spans]

        def mid(t):
            j = bisect.bisect_right(starts, t) - 1
            return j >= 0 and spans[j][0] < t < spans[j][1]
        for k, i in enumerate(insns):
            if i.mnemonic != "jmp" or not i.operands or i.operands[0].type != X.X86_OP_REG:
                continue
            n = None
            tab = None
            idx = None
            rel = None
            bytetab = None
            bidx = None
            bound = False
            dirty = False
            live = set()
            window = insns[max(0, k - 32):k]
            for q, p in enumerate(reversed(window)):
                if tab is None and rel is None and p.mnemonic in ("mov", "movsxd") and len(p.operands) == 2 and p.operands[1].type == X.X86_OP_MEM:
                    m = p.operands[1].mem
                    if m.index and m.scale == 4 and 0 < m.disp < self.img.size and m.base != X.X86_REG_RIP:
                        tab = base + m.disp
                        idx = {self.canon(m.index)}
                        live = set(idx)
                        continue
                    if p.mnemonic == "movsxd" and m.index and m.scale == 4 and m.disp == 0 and m.base not in (0, X.X86_REG_RIP):
                        b = self.canon(m.base)
                        for r in reversed(insns[max(0, k - 64):k - 1 - q]):
                            if r.mnemonic == "lea" and len(r.operands) == 2 and r.operands[0].type == X.X86_OP_REG and self.canon(r.operands[0].reg) == b:
                                rm = r.operands[1].mem
                                if rm.base == X.X86_REG_RIP and not rm.index:
                                    rel = r.address + r.size + rm.disp
                                break
                            if r.operands and r.operands[0].type == X.X86_OP_REG and self.canon(r.operands[0].reg) == b:
                                break
                        if rel is not None:
                            idx = {self.canon(m.index)}
                            live = set(idx)
                        continue
                if (tab is not None or rel is not None) and n is None:
                    if p.mnemonic == "cdqe" and "rax" in live:
                        continue
                    if p.mnemonic in ("mov", "movsxd", "movzx") and len(p.operands) == 2 and p.operands[0].type == X.X86_OP_REG and p.operands[1].type == X.X86_OP_REG and self.canon(p.operands[0].reg) in idx:
                        idx.add(self.canon(p.operands[1].reg))
                        live.discard(self.canon(p.operands[0].reg))
                        live.add(self.canon(p.operands[1].reg))
                        continue
                if tab is not None and bytetab is None and p.mnemonic == "movzx" and len(p.operands) == 2 and p.operands[1].type == X.X86_OP_MEM and p.operands[1].size == 1:
                    m = p.operands[1].mem
                    dst = p.operands[0].reg
                    if m.index and m.scale == 1 and 0 < m.disp < self.img.size and self.canon(dst) in idx:
                        bytetab = base + m.disp
                        bidx = self.canon(m.index)
                        live = {bidx}
                        continue
                if (n is None and idx and p.mnemonic == "and" and len(p.operands) == 2 and p.operands[0].type == X.X86_OP_REG and
                        p.operands[0].size >= 4 and p.operands[1].type == X.X86_OP_IMM and 0 < p.operands[1].imm < 4096 and
                        not p.operands[1].imm & (p.operands[1].imm + 1) and self.canon(p.operands[0].reg) in live):
                    n = p.operands[1].imm + 1
                    bound = not any(p.address < t <= i.address for t in dt)
                if n is None and p.mnemonic == "cmp" and len(p.operands) == 2 and p.operands[1].type == X.X86_OP_IMM:
                    n = p.operands[1].imm + 1
                    nxt = window[len(window) - q] if q else i
                    r0 = p.operands[0]
                    bound = (r0.type == X.X86_OP_REG and nxt.mnemonic == "ja" and self.canon(r0.reg) in live and
                             not any(nxt.address < t <= i.address for t in dt))
                    continue
                if n is None and live and any(self.canon(r) in live for r in p.regs_access()[1]):
                    dirty = True
            if tab is None and rel is None:
                continue
            self._jt_cand.add(i.address)
            if bytetab is not None:
                gap = bytetab - tab if rel is None else 0
                if n and 0 < n <= 4096:
                    n = max(self.img.code(bytetab, n)) + 1
                elif 0 < gap <= 4 * 4096 and not gap % 4:
                    n = gap // 4
                    bound = True
                else:
                    continue
            cap = n if n and 0 < n <= 4096 else 256
            mine = set()
            full = bound and not dirty and n and 0 < n <= 4096
            for j in range(cap):
                try:
                    e = int.from_bytes(self.img.code((tab if rel is None else rel) + 4 * j, 4), "little", signed=rel is not None)
                except Exception:
                    full = False
                    break
                t = base + e if rel is None else rel + e
                ok = lo <= t < hi and self.owner_of(t) in (None, owner) and not mid(t)
                if not ok:
                    full = False
                    if n and bound and not dirty:
                        continue
                    break
                mine.add(t)
            out |= mine
            self._jt_all |= mine
            if full and mine:
                self._jt[i.address] = mine
            elif bytetab is None:
                scan = set()
                for j in range(4096):
                    try:
                        e = int.from_bytes(self.img.code((tab if rel is None else rel) + 4 * j, 4), "little", signed=rel is not None)
                    except Exception:
                        break
                    t = base + e if rel is None else rel + e
                    if not (lo <= t < hi and self.owner_of(t) in (None, owner)) or mid(t):
                        break
                    scan.add(t)
                self._jt_scan[i.address] = scan
        return out

    def add_jt(self, insns, addrs, known_starts, owner=None):
        text_lo = self.img.base + self.img.text[1]
        text_hi = text_lo + self.img.text[2]
        span_lo = min(addrs) - 0x100000
        span_hi = max(addrs) + 0x100000
        for _ in range(8):
            new = [t for t in self.jt_targets(insns, max(text_lo, span_lo), min(text_hi, span_hi), owner) if t not in addrs and (t == owner or (t - self.img.base) not in (known_starts or ()))]
            if not new:
                break
            for t in new:
                more, ma = self.rd_decode(t, text_lo, text_hi, known_starts or set())
                for i in more:
                    if i.address not in addrs:
                        insns.append(i)
                        addrs.add(i.address)
        insns.sort(key=lambda i: i.address)
        return insns, addrs

    def lift_synthetic(self, start_rva, known_starts, name=None):
        text_lo = self.img.base + self.img.text[1]
        text_hi = text_lo + self.img.text[2]
        insns, addrs = self.rd_decode(self.img.base + start_rva, text_lo, text_hi, known_starts)
        if not insns:
            return None
        insns, addrs = self.add_jt(insns, addrs, known_starts)
        return self._emit(name or f"f_{start_rva + self.img.name_off:x}", insns, addrs, known_starts, eh=False, ranges=None, entry=self.img.base + start_rva)

    def lift_function(self, func, name=None, known_starts=None):
        ranges = [(func["start"], func["end"])] + func.get("chunks", [])
        start = func["start"]
        name = name or f"f_{start + self.img.name_off:x}"
        insns = []
        addrs = set()
        for b, e in ranges:
            for i in self.disasm_range(b, e):
                insns.append(i)
                addrs.add(i.address)
        self.extend_tail(insns, addrs, known_starts)
        insns, addrs = self.add_jt(insns, addrs, known_starts, owner=start)
        eh = bool(func.get("unwind", {}).get("flags", 0) & 3)
        self.seh = eh and self.has_scope_table(func.get("unwind", {}), ranges)
        entry = start if insns and min(i.address for i in insns) < start else None
        return self._emit(name, insns, addrs, known_starts, eh=eh, ranges=ranges, entry=entry)

    def extend_tail(self, insns, addrs, known_starts):
        if not insns:
            return
        last = max(insns, key=lambda i: i.address)
        if self.strip_hint(last).mnemonic.split()[-1] in ("ret", "retn", "jmp", "ud2", "int3", "hlt"):
            return
        text_lo = self.img.base + self.img.text[1]
        text_hi = text_lo + self.img.text[2]
        a = last.address + last.size
        for _ in range(64):
            if not text_lo <= a < text_hi or a in addrs or (a - self.img.base) in (known_starts or ()):
                return
            got = list(self.md.disasm(self.img.code(a, 16), a, count=1))
            if not got:
                return
            i = got[0]
            insns.append(i)
            addrs.add(a)
            if self.strip_hint(i).mnemonic.split()[-1] in ("ret", "retn", "jmp", "ud2", "int3", "hlt"):
                return
            a += i.size

    def has_scope_table(self, info, ranges):
        hd = info.get("hdata")
        if hd is None or hd + 4 > len(self.img.mem):
            return False
        n = self.img.u32(hd)
        if not 1 <= n <= 256 or hd + 4 + 16 * n > len(self.img.mem):
            return False
        inside = lambda a: any(b <= a < e for b, e in ranges)
        for i in range(n):
            b, e, h, t = struct.unpack_from("<IIII", self.img.mem, hd + 4 + 16 * i)
            if not (inside(b) and b < e and (inside(e - 1) or any(e == x for _, x in ranges))):
                return False
            if t and not inside(t):
                return False
            if h != 1 and not 0 < h < len(self.img.mem):
                return False
        return True

    RESUMABLE = {"RtlUnwindEx", "_setjmp", "setjmp", "_setjmpex", "__intrinsic_setjmp", "__intrinsic_setjmpex"}

    def calls_rtlunwind(self, insns):
        for i in insns:
            if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == X.X86_OP_MEM and i.operands[0].mem.base == X.X86_REG_RIP:
                slot = i.address + i.size + i.operands[0].mem.disp
                if self.img.imports.get(slot, ("", ""))[1] in self.RESUMABLE:
                    return True
        return False

    def eh_wrap(self, body_lines, addrs, lo, hi):
        body = "\n".join(body_lines[1:-1])
        body = re.sub(r"((?:f_[0-9a-f]+\(c\)|y0_dispatch\([^;]*\)|y0_trap\([^;]*\)));return;", r"y0_eh_leave(&_eh);\1;@RET@", body)
        body = body.replace("return;", "y0_eh_leave(&_eh);return;").replace("@RET@", "return;")
        if getattr(self, "seh", False):
            body = re.sub(r"^L_([0-9a-f]+):;", r"L_\1:;*(volatile uint64_t*)&c->rip=0x\1ULL;", body, flags=re.M)
        cases = "".join(f"case 0x{a:x}ULL:goto L_{a:x};" for a in sorted(addrs))
        pro = (f"y0_eh_frame _eh;y0_eh_enter(&_eh,c,0x{lo:x}u,0x{hi:x}u);"
               f"if(setjmp(_eh.jb)){{switch(_eh.resume){{{cases}default:y0_eh_leave(&_eh);y0_trap(c,_eh.resume,\"bad resume\");return;}}}}")
        return "\n".join([body_lines[0], pro, body, "}"])

    def tail(self, tgt, known_starts):
        tgt &= 0xFFFFFFFFFFFFFFFF
        trva = tgt - self.img.base
        if known_starts is not None and trva in known_starts:
            return f"f_{trva + self.img.name_off:x}(c);return;"
        return f"y0_dispatch(c,0x{tgt:x}ULL);return;"

    DEAD_OK = {"add", "sub", "and", "or", "xor", "cmp", "test", "adc", "sbb", "inc", "dec", "neg"}
    ALL6 = ("CF", "PF", "AF", "ZF", "SF", "OF")

    def flag_sets(self, i):
        e = i.eflags
        w, r = set(), set()
        for f in self.ALL6:
            if e & (getattr(X, "X86_EFLAGS_MODIFY_" + f) | getattr(X, "X86_EFLAGS_RESET_" + f) | getattr(X, "X86_EFLAGS_UNDEFINED_" + f) | getattr(X, "X86_EFLAGS_SET_" + f, 0)):
                w.add(f)
            if e & getattr(X, "X86_EFLAGS_TEST_" + f):
                r.add(f)
        m = i.mnemonic.split(" ")[-1]
        if m.startswith("f"):
            w, r = (set(self.ALL6) if m in ("fcomi", "fcomip", "fucomi", "fucomip", "fcompi", "fucompi") else set()), set()
        if m in ("adcx", "adox"):
            w = r = {"CF" if m == "adcx" else "OF"}
        if m in ("shl", "sal", "shr", "sar", "rol", "ror", "shld", "shrd") and len(i.operands) >= 2 and i.operands[-1].type != X.X86_OP_IMM:
            r |= w
        if m in ("pushf", "pushfq", "pushfd", "lahf", "into", "salc") or m.startswith("cmov") or m.startswith("fcmov") or m.startswith("set") or m.startswith("j") or m in ("adc", "sbb", "rcl", "rcr", "loope", "loopne", "loopz", "loopnz"):
            if m.startswith("cmov") or m.startswith("fcmov") or m.startswith("set") or m.startswith("j") or m in ("pushf", "pushfq", "pushfd", "lahf", "into", "salc"):
                r |= set(self.ALL6)
            else:
                r.add("CF")
        return w, r

    CC_READS = {"o": "OF", "no": "OF", "b": "CF", "c": "CF", "nae": "CF", "ae": "CF", "nb": "CF", "nc": "CF",
                "e": "ZF", "z": "ZF", "ne": "ZF", "nz": "ZF", "be": "CF ZF", "na": "CF ZF", "a": "CF ZF", "nbe": "CF ZF",
                "s": "SF", "ns": "SF", "p": "PF", "pe": "PF", "np": "PF", "po": "PF", "l": "SF OF", "nge": "SF OF",
                "ge": "SF OF", "nl": "SF OF", "le": "ZF SF OF", "ng": "ZF SF OF", "g": "ZF SF OF", "nle": "ZF SF OF"}

    def cc_reads(self, m):
        if m in ("jcxz", "jecxz", "jrcxz", "jmp"):
            return set()
        for pre in ("cmov", "set", "j"):
            if m.startswith(pre) and m[len(pre):] in self.CC_READS:
                return set(self.CC_READS[m[len(pre):]].split())
        return None

    def flag_liveness(self, insns, known_starts):
        bit = {f: 1 << k for k, f in enumerate(self.ALL6)}
        ALL = (1 << len(self.ALL6)) - 1
        exit_live = 0 if self.abi_flags else ALL
        idx = {i.address: k for k, i in enumerate(insns)}
        base = self.img.base
        n = len(insns)
        succ, wm, rm, kind = [], [], [], []
        for i in insns:
            m = i.mnemonic.split(" ")[-1]
            w, r = self.flag_sets(i)
            cr = self.cc_reads(m)
            if cr is not None:
                r = cr
            wm.append(sum(bit[f] for f in w))
            rm.append(sum(bit[f] for f in r))
            s, k = [], 0
            if m in ("ret", "retn", "retf"):
                k = 1
            elif m in ("ud2", "int3", "hlt", "iretd", "iretq") or m.startswith("loop"):
                k = 2
            elif m == "call":
                k = 3
            if m in CFLOW and not m.startswith("loop"):
                op = i.operands[0] if i.operands else None
                if op is None or op.type != X.X86_OP_IMM:
                    k = 2
                elif op.imm in idx:
                    s.append(idx[op.imm])
                elif known_starts is not None and (op.imm - base) in known_starts:
                    k = k or 4
                else:
                    k = 2
            if k in (0, 3, 4) and m != "jmp":
                nxt = i.address + i.size
                if nxt in idx:
                    s.append(idx[nxt])
                elif k == 0:
                    k = 2
            succ.append(s)
            kind.append(k)
        out = [0] * n
        inn = [0] * n
        changed = True
        while changed:
            changed = False
            for k in range(n - 1, -1, -1):
                kd = kind[k]
                if kd == 2:
                    o = ALL
                else:
                    o = 0
                    for t in succ[k]:
                        o |= inn[t]
                    if kd in (1, 4):
                        o |= exit_live
                if kd == 3:
                    v = exit_live
                else:
                    v = (o & ~wm[k]) | rm[k]
                if o != out[k] or v != inn[k]:
                    out[k], inn[k] = o, v
                    changed = True
        dead, live = set(), {}
        for k, i in enumerate(insns):
            m = i.mnemonic.split(" ")[-1]
            if m in self.DEAD_OK and wm[k] and not (wm[k] & out[k]):
                dead.add(i.address)
            live[i.address] = {f for f in self.ALL6 if out[k] & bit[f]}
        return dead, live

    def dead_flag_insns(self, insns, targets):
        dead = set()
        live = set(self.ALL6)
        for k in range(len(insns) - 1, -1, -1):
            i = insns[k]
            m = i.mnemonic.split(" ")[-1]
            nxt = insns[k + 1] if k + 1 < len(insns) else None
            if nxt is None or nxt.address in targets or nxt.address != i.address + i.size or m in CFLOW or m in TERM:
                live = set(self.ALL6)
            if self.abi_flags and m in ("ret", "retn"):
                live = set()
            if m == "call":
                live = set() if self.abi_flags else set(self.ALL6)
                continue
            w, r = self.flag_sets(i)
            if m in self.DEAD_OK and w and not (w & live):
                dead.add(i.address)
            live = (live - w) | r
        return dead

    def private_insns(self, insns, addrs, entry, eh):
        lf = self.lift
        idx = {i.address: k for k, i in enumerate(insns)}
        small = 1 << 20

        def succ(i, k):
            m = i.mnemonic.split(" ")[-1]
            out = []
            if m in ("ret", "retn", "retf", "ud2", "int3", "hlt", "iretd", "iretq"):
                return out
            if m in CFLOW:
                op = i.operands[0]
                if op.type != X.X86_OP_IMM:
                    return list(addrs) if m == "jmp" else out
                if op.imm in idx:
                    out.append(op.imm)
                if m == "jmp":
                    return out
            nxt = i.address + i.size
            if nxt in idx:
                out.append(nxt)
            return out

        def xfer(i, S):
            m = i.mnemonic.split(" ")[-1]
            if m == "call":
                return S & KEEP_CALL
            try:
                wr = set()
                for r in i.regs_access()[1]:
                    g = lf.gpr(r)
                    if g:
                        wr.add(g[0])
            except Exception:
                return frozenset(("rsp",))
            ops = i.operands
            new = set(S) - wr
            if m == "lea" and ops[0].type == X.X86_OP_REG and ops[0].size == 8:
                mm = ops[1].mem
                if mm.base in R64 and R64[mm.base] in S and not mm.index and not mm.segment:
                    new.add(R64[ops[0].reg])
            elif m == "mov" and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG \
                    and ops[0].size == 8 and ops[1].reg in R64 and R64[ops[1].reg] in S:
                new.add(R64[ops[0].reg])
            elif m in ("add", "sub") and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[0].size == 8 \
                    and ops[1].type == X.X86_OP_IMM and abs(ops[1].imm) < small and ops[0].reg in R64 and R64[ops[0].reg] in S:
                new.add(R64[ops[0].reg])
            new.add("rsp")
            return frozenset(new)

        start = entry if entry is not None else insns[0].address
        st = {start: frozenset(("rsp",))}
        work = [start]
        if eh:
            st = {i.address: frozenset(("rsp",)) for i in insns}
            work = []
        while work:
            a = work.pop()
            k = idx[a]
            i = insns[k]
            out = xfer(i, st[a])
            for t in succ(i, k):
                old = st.get(t)
                nw = out if old is None else old & out
                if nw != old:
                    st[t] = nw
                    work.append(t)
        plain = set()
        for a, S in st.items():
            i = insns[idx[a]]
            if i.mnemonic.split(" ")[-1] == "lea":
                continue
            for op in i.operands:
                if op.type == X.X86_OP_MEM and not op.mem.segment and op.mem.base in R64 and R64[op.mem.base] in S:
                    plain.add(a)
        return plain

    def _emit(self, name, insns, addrs, known_starts, eh=False, ranges=None, entry=None):
        has_ijmp = any(i.mnemonic == "jmp" and i.operands and i.operands[0].type != X.X86_OP_IMM for i in insns)
        eh = eh or self.calls_rtlunwind(insns)
        jt = getattr(self, "_jt", {})
        self._ij_cases = {}
        for i in insns:
            if i.mnemonic == "jmp" and i.operands and i.operands[0].type != X.X86_OP_IMM:
                if i.address in jt and jt[i.address] <= addrs:
                    self._ij_cases[i.address] = jt[i.address]
                elif getattr(self, "_jt_scan", {}).get(i.address):
                    self._ij_cases[i.address] = (self._jt_scan[i.address] | self._jt_all) & addrs
                elif self.addr_taken is not None and i.address not in getattr(self, "_jt_cand", ()) and self.ptr_jump(insns, i):
                    self._ij_cases[i.address] = (self.addr_taken & addrs) | (getattr(self, "_jt_all", set()) & addrs)
                else:
                    self._ij_cases[i.address] = addrs
        targets = set(addrs) if eh else set()
        for v in self._ij_cases.values():
            targets |= v
        for i in insns:
            if i.mnemonic in CFLOW and i.operands and i.operands[0].type == X.X86_OP_IMM:
                targets.add(i.operands[0].imm)
        if has_ijmp or eh or not self.flag_global:
            dead, live_out = self.dead_flag_insns(insns, targets), {}
        else:
            dead, live_out = self.flag_liveness(insns, known_starts)
        lf = self.lift
        lf.ro_plain = self.private_mem
        lf.plain = self.private_insns(insns, addrs, entry, eh) if self.private_mem and insns else set()
        lines = [f"void {name}(y0_ctx* c){{"]
        if entry is not None and insns and insns[0].address != entry:
            targets.add(entry)
            lines.append(f"goto L_{entry:x};")
        unsupported = []
        base = self.img.base
        prev = None
        for idx, i in enumerate(insns):
            if prev is not None and prev.mnemonic.split(" ")[-1] not in TERM and prev.address + prev.size not in addrs:
                lines.append(self.tail(prev.address + prev.size, known_starts))
            prev = i
            if i.address in targets:
                lines.append(f"L_{i.address:x}:;")
            m = i.mnemonic
            try:
                if m in CFLOW:
                    op = i.operands[0]
                    if op.type != X.X86_OP_IMM:
                        if m == "jmp":
                            tgt = f"Y0_LD(uint64_t,{self.lift.addr(op, i)})" if op.type == X.X86_OP_MEM else self.lift.rd_reg(op.reg)
                            cases = "".join(f"case 0x{a:x}ULL:goto L_{a:x};" for a in sorted(self._ij_cases.get(i.address, addrs)))
                            lines.append(f"{{uint64_t _t={tgt};switch(_t){{{cases}default:y0_dispatch(c,_t);return;}}}}")
                            continue
                        raise Unsupported(f"indirect {m}")
                    tgt = op.imm
                    if m == "jmp":
                        if tgt in addrs:
                            lines.append(f"goto L_{tgt:x};")
                        else:
                            lines.append(self.tail(tgt, known_starts))
                        continue
                    br = f"goto L_{tgt:x};" if tgt in addrs else self.tail(tgt, known_starts)
                    if m in ("jrcxz", "jecxz", "jcxz"):
                        reg = {"jrcxz": "c->rcx", "jecxz": "(c->rcx&0xffffffff)", "jcxz": "(c->rcx&0xffff)"}[m]
                        lines.append(f"if(!({reg})){{{br}}}")
                        continue
                    if m in ("loop", "loope", "loopne"):
                        cond = {"loop": "", "loope": "&&(c->rflags&Y0_ZF)", "loopne": "&&!(c->rflags&Y0_ZF)"}[m]
                        lines.append(f"c->rcx--;if(c->rcx{cond}){{{br}}}")
                        continue
                    cc = JCC[m]
                    lines.append(f"{{uint64_t F=c->rflags;if({CC[cc]}){{{br}}}}}")
                    continue
                if m == "call":
                    op = i.operands[0]
                    ret = i.address + i.size
                    push = f"c->rsp-=8;Y0_ST(uint64_t,c->rsp,0x{ret:x}ULL);"
                    chk = f"Y0_RETCHECK(c,_rs,0x{ret:x}ULL);"
                    if op.type == X.X86_OP_IMM:
                        imm = op.imm & 0xFFFFFFFFFFFFFFFF
                        trva = imm - base
                        if known_starts is None or trva in known_starts:
                            callx = f"f_{trva + self.img.name_off:x}(c);"
                        else:
                            callx = f"y0_dispatch(c,0x{imm:x}ULL);"
                        lines.append(f"{{uint64_t _rs;{push}_rs=c->rsp;{callx}{chk}}}")
                    else:
                        tgt = self.lift.rd_reg(op.reg) if op.type == X.X86_OP_REG else f"Y0_LD(uint64_t,{self.lift.addr(op, i)})"
                        lines.append(f"{{uint64_t _ct={tgt};uint64_t _rs;{push}_rs=c->rsp;y0_dispatch(c,_ct);{chk}}}")
                    continue
                base_m, rep = self.str_op(i)
                is_xmm = any(o.type == X.X86_OP_REG and "xmm" in i.reg_name(o.reg) for o in i.operands)
                if base_m in REP_STR and not (is_xmm and base_m in ("movsd", "cmpsd")):
                    for ln in self.lift_string(i, REP_STR[base_m], rep):
                        lines.append(ln)
                    continue
                self.lift.dead_flags = i.address in dead
                self.lift.live_flags = live_out.get(i.address)
                try:
                    for ln in self.lift.lift_insn(i, targets):
                        lines.append(ln)
                finally:
                    self.lift.dead_flags = False
                    self.lift.live_flags = None
            except Unsupported as ex:
                unsupported.append((i.address, m, ex.what))
                lines.append(f"y0_trap(c,0x{i.address:x}ULL,\"unsupported:{m}\");return;")
        if prev is not None and prev.mnemonic.split(" ")[-1] not in TERM and prev.address + prev.size not in addrs:
            lines.append(self.tail(prev.address + prev.size, known_starts))
        lines.append("}")
        lines = [PLAIN_MARK.sub(r"Y0_\1P(\2,(", ln).replace("@P@", "") for ln in lines]
        lf.plain = set()
        lf.ro_plain = False
        if eh:
            base_ = self.img.base
            if ranges:
                lo, hi = min(b for b, e in ranges), max(e for b, e in ranges)
            else:
                lo, hi = min(addrs) - base_, max(addrs) - base_ + 16
            body = self.eh_wrap(lines, addrs, lo + self.img.name_off, hi + self.img.name_off)
            if self.stack_plain:
                body = STACK_ACC.sub(r"Y0_\1P(\2,\3c->rsp", body)
        else:
            body = "\n".join(lines)
            if self.icache:
                body = body.replace("y0_dispatch(c,", "Y0_DISPATCH(c,")
            if self.stack_plain:
                body = STACK_ACC.sub(r"Y0_\1P(\2,\3c->rsp", body)
            if self.promote:
                custom = set()
                if self.abi_calls:
                    for x in set(re.findall(r"\bf_([0-9a-f]+)\(c\);", body)):
                        if self.custom_conv(int(x, 16) - self.img.name_off, known_starts):
                            custom.add("f_" + x)
                body = promote_regs(body, self.abi_calls, custom)
        defined = set(re.findall(r"^L_([0-9a-f]+):;", body, re.M))
        used = set(re.findall(r"goto L_([0-9a-f]+);", body))
        if used - defined:
            raise Unsupported(f"undefined labels {sorted(used - defined)[:3]}")
        return body, unsupported, len(insns)

    def can_lift(self, func):
        try:
            _, uns, n = self.lift_function(func)
            return len(uns) == 0, n, uns
        except Unsupported as ex:
            return False, 0, [("?", "?", ex.what)]
        except Exception as ex:
            return False, 0, [("?", "?", str(ex))]
