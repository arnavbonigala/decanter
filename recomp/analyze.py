import collections
import json
import os
import re
import struct
import sys

import capstone
from capstone import x86_const as X

from y0pe import Image, DEFAULT_EXE

OUT = os.environ.get("Y0_OUT") or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "out")

GROUPS = {
    X.X86_GRP_SSE1: "sse1", X.X86_GRP_SSE2: "sse2", X.X86_GRP_SSE3: "sse3",
    X.X86_GRP_SSSE3: "ssse3", X.X86_GRP_SSE41: "sse4.1", X.X86_GRP_SSE42: "sse4.2",
    X.X86_GRP_SSE4A: "sse4a", X.X86_GRP_AVX: "avx", X.X86_GRP_AVX2: "avx2",
    X.X86_GRP_AVX512: "avx512", X.X86_GRP_FMA: "fma", X.X86_GRP_FMA4: "fma4",
    X.X86_GRP_F16C: "f16c", X.X86_GRP_AES: "aes", X.X86_GRP_PCLMUL: "pclmul",
    X.X86_GRP_BMI: "bmi", X.X86_GRP_BMI2: "bmi2", X.X86_GRP_MMX: "mmx",
    X.X86_GRP_3DNOW: "3dnow", X.X86_GRP_SHA: "sha", X.X86_GRP_FPU: "x87",
    X.X86_GRP_XOP: "xop", X.X86_GRP_ADX: "adx",
}

MIDDLEWARE = {
    "CRI (ADX/ACB/USM/Sofdec/Atom)": rb"CRI |CRIWARE|criAtom|criMana|criFs|CRI Middleware|CRI ADX|Sofdec|cri_",
    "Havok": rb"Havok|hkp[A-Z]|hkBase",
    "Scaleform": rb"Scaleform|GFx",
    "Bink": rb"Bink|RAD Game Tools",
    "Wwise": rb"Wwise|AkSound",
    "FMOD": rb"FMOD",
    "PhysX": rb"PhysX|NxPhysics",
    "Lua": rb"lua_|Lua 5\.",
    "zlib": rb"inflate \d|deflate \d|Jean-loup Gailly",
    "Steam": rb"SteamAPI|steam_api|ISteam",
    "GOG Galaxy": rb"Galaxy|galaxy",
    "Denuvo/Steam DRM": rb"Denuvo|\.bind|SteamStub",
    "DirectX/HLSL": rb"D3DCompile|vs_5_0|ps_5_0|cs_5_0",
    "XInput": rb"XInput",
    "DirectInput": rb"DirectInput8Create",
    "Dragon Engine/Magical-V": rb"Dragon Engine|Magical",
    "libtgsa": rb"tgsa|TGSA",
    "Boost": rb"boost::",
    "MSVC CRT": rb"Microsoft Visual C\+\+ Runtime|R6016|R6025|_CorExeMain",
    "OpenSSL/crypto": rb"OpenSSL|SHA256|AES",
    "Speed Tree": rb"SpeedTree",
    "Simplygon/Umbra": rb"Umbra|Simplygon",
}

THREAD_APIS = re.compile(r"Interlocked|CriticalSection|Mutex|Semaphore|Event|WaitFor|Thread|Fiber|SRW|ConditionVariable|Tls|Fls|Sleep|SwitchToThread|Barrier")


def disasm_function(md, img, start, end):
    code = img.code(img.base + start, end - start)
    insns = []
    off = 0
    while off < len(code):
        got = False
        for i in md.disasm(code[off:], img.base + start + off):
            insns.append(i)
            off += i.size
            got = True
        if off < len(code):
            insns.append(None)
            off += 1
        if not got and off >= len(code):
            break
    return insns


def classify(i, img):
    m = i.mnemonic
    cls = None
    for g in i.groups:
        if g in GROUPS:
            cls = GROUPS[g]
            break
    if cls is None and m.startswith("f") and m not in ("fence",):
        cls = "x87"
    return cls


def main(path=DEFAULT_EXE):
    os.makedirs(OUT, exist_ok=True)
    img = Image(path)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    md.detail = True
    md.skipdata = False
    funcs, n_rf, n_chunks = img.functions()
    base = img.base
    iat = set(img.imports)
    rep = {}
    rep["file"] = {"size": os.path.getsize(path), "image_base": hex(base),
                   "entry_rva": hex(img.pe.OPTIONAL_HEADER.AddressOfEntryPoint),
                   "linker": f"{img.pe.OPTIONAL_HEADER.MajorLinkerVersion}.{img.pe.OPTIONAL_HEADER.MinorLinkerVersion}",
                   "timestamp": img.pe.FILE_HEADER.TimeDateStamp,
                   "dll_characteristics": hex(img.pe.OPTIONAL_HEADER.DllCharacteristics)}
    rep["sections"] = [{"name": s.Name.rstrip(b"\0").decode(), "rva": hex(s.VirtualAddress),
                        "vsize": s.Misc_VirtualSize, "rawsize": s.SizeOfRawData,
                        "entropy": round(s.get_entropy(), 2), "flags": hex(s.Characteristics)}
                       for s in img.pe.sections]
    imps = collections.defaultdict(list)
    for e in img.pe.DIRECTORY_ENTRY_IMPORT:
        for i in e.imports:
            imps[e.dll.decode()].append(i.name.decode() if i.name else f"ord_{i.ordinal}")
    rep["imports"] = imps
    rep["exports"] = [(e.ordinal, e.name.decode() if e.name else None, hex(e.address))
                      for e in getattr(img.pe, "DIRECTORY_ENTRY_EXPORT", type("x", (), {"symbols": []})).symbols]
    rep["pdata"] = {"runtime_functions": n_rf, "chained_chunks": n_chunks, "functions": len(funcs)}

    handlers = collections.Counter()
    sizes = []
    mn = collections.Counter()
    cls_insn = collections.Counter()
    cls_func = collections.Counter()
    ind = collections.Counter()
    atomics = collections.Counter()
    special = collections.Counter()
    bad_bytes = 0
    total = 0
    call_targets = set()
    func_starts = set(f["start"] for f in funcs)
    imp_calls = collections.Counter()
    jt_funcs = 0
    rows = []
    for f in funcs:
        if f["unwind"].get("handler"):
            handlers[f["unwind"]["handler"]] += 1
        ranges = [(f["start"], f["end"])] + f["chunks"]
        size = sum(e - b for b, e in ranges)
        sizes.append(size)
        seen_cls = set()
        has_jt = False
        n = 0
        for b, e in ranges:
            for i in disasm_function(md, img, b, e):
                if i is None:
                    bad_bytes += 1
                    continue
                n += 1
                m = i.mnemonic
                mn[m] += 1
                c = classify(i, img)
                if c:
                    cls_insn[c] += 1
                    seen_cls.add(c)
                pre = i.prefix[0]
                if pre == 0xF0:
                    atomics["lock " + m] += 1
                if m in ("xchg",) and any(o.type == X.X86_OP_MEM for o in i.operands):
                    atomics["xchg mem (implicit lock)"] += 1
                if m in ("mfence", "lfence", "sfence", "pause"):
                    atomics[m] += 1
                if m in ("cpuid", "rdtsc", "rdtscp", "syscall", "int", "int3", "ud2", "xgetbv",
                         "ldmxcsr", "stmxcsr", "fldcw", "fnstcw", "fnstsw", "lahf", "sahf",
                         "pushfq", "popfq", "hlt", "in", "out", "sidt", "sgdt", "str"):
                    special[m] += 1
                if any(r == X.X86_REG_GS for o in i.operands if o.type == X.X86_OP_MEM for r in [o.mem.segment]):
                    special["gs: access"] += 1
                if m in ("call", "jmp"):
                    op = i.operands[0]
                    if op.type == X.X86_OP_IMM:
                        if m == "call":
                            call_targets.add(op.imm - base)
                        elif op.imm - base in func_starts and op.imm - base != f["start"]:
                            ind[f"{m} direct to other function (tail call)"] += 1
                    elif op.type == X.X86_OP_REG:
                        ind[f"{m} reg"] += 1
                        if m == "jmp":
                            has_jt = True
                    else:
                        if op.mem.base == X.X86_REG_RIP:
                            tgt = i.address + i.size + op.mem.disp
                            if tgt in iat:
                                ind[f"{m} [IAT]"] += 1
                                imp_calls[img.imports[tgt][1]] += 1
                            else:
                                ind[f"{m} [rip+disp] (fn ptr global)"] += 1
                        elif op.mem.index != 0:
                            ind[f"{m} [base+index*scale] (table)"] += 1
                            if m == "jmp":
                                has_jt = True
                        else:
                            ind[f"{m} [reg+disp] (vtable/fn ptr)"] += 1
        total += n
        jt_funcs += has_jt
        for c in seen_cls:
            cls_func[c] += 1
        rows.append((f["start"], size, n))

    no_pdata = sorted(t for t in call_targets if t not in func_starts and img.text[1] <= t < img.text[1] + img.text[2])
    with open(os.path.join(OUT, "functions.csv"), "w") as fh:
        fh.write("rva,size,symbol,source\n")
        for s, size, n in rows:
            fh.write(f"0x{s:x},{size},f_{s:x},pdata\n")
        for t in no_pdata:
            fh.write(f"0x{t:x},,f_{t:x},calltarget\n")

    sizes.sort()
    def pct(p):
        return sizes[min(len(sizes) - 1, int(len(sizes) * p))]
    buckets = collections.Counter()
    for s in sizes:
        for lim in (16, 64, 256, 1024, 4096, 16384, 65536, 1 << 30):
            if s <= lim:
                buckets[lim] += 1
                break
    rep["functions"] = {
        "count_pdata_roots": len(funcs), "instructions": total, "undecodable_bytes_in_ranges": bad_bytes,
        "code_bytes_in_functions": sum(sizes), "text_size": img.text[2],
        "size_min": sizes[0], "size_p50": pct(.5), "size_p90": pct(.9), "size_p99": pct(.99), "size_max": sizes[-1],
        "size_buckets_le": {str(k): buckets[k] for k in sorted(buckets)},
        "direct_call_targets_without_pdata": len(no_pdata),
        "functions_with_indirect_jmp": jt_funcs,
    }
    hnames = {}
    for h, c in handlers.most_common():
        hnames[hex(h)] = c
    rep["exception_handlers"] = hnames
    rep["indirect"] = dict(ind.most_common())
    rep["import_call_sites_top"] = imp_calls.most_common(40)
    rep["isa_insn"] = dict(cls_insn.most_common())
    rep["isa_func"] = dict(cls_func.most_common())
    rep["atomics"] = dict(atomics.most_common())
    rep["special"] = dict(special.most_common())
    rep["mnemonics_top"] = mn.most_common(150)
    rep["mnemonics_all"] = dict(mn)
    rep["thread_imports"] = sorted(n for v in imps.values() for n in v if THREAD_APIS.search(n))

    blob = bytes(img.mem)
    mw = {}
    for k, rx in MIDDLEWARE.items():
        hits = re.findall(rx, blob)
        if hits:
            mw[k] = len(hits)
    rep["middleware_string_hits"] = mw
    strs = set()
    for m in re.finditer(rb"[ -~]{6,120}", blob):
        s = m.group().decode()
        if re.search(r"(?i)cri|havok|scaleform|bink|wwise|fmod|physx|lua|zlib|copyright|version|\(c\)|ver\.|galaxy|steam|denuvo|middleware|library", s):
            strs.add(s)
    with open(os.path.join(OUT, "interesting_strings.txt"), "w") as fh:
        fh.write("\n".join(sorted(strs)))
    with open(os.path.join(OUT, "analysis.json"), "w") as fh:
        json.dump(rep, fh, indent=1, default=str)
    print(json.dumps({k: v for k, v in rep.items() if k not in ("mnemonics_all", "imports")}, indent=1, default=str))


if __name__ == "__main__":
    main(*sys.argv[1:])
