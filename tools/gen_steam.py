import json, os, re, shutil, subprocess, sys, tempfile

HEADERS = ["steam_api.h", "steam_gameserver.h", "isteamnetworkingsockets.h", "isteamnetworkingmessages.h", "isteamnetworkingutils.h", "steamnetworkingfakeip.h"]
STUB = """#pragma once
typedef __SIZE_TYPE__ size_t;
#define NULL 0
extern "C" { void* memset(void*, int, size_t); void* memcpy(void*, const void*, size_t); int memcmp(const void*, const void*, size_t);
int strcmp(const char*, const char*); size_t strlen(const char*); char* strncpy(char*, const char*, size_t);
int strncmp(const char*, const char*, size_t); int snprintf(char*, size_t, const char*, ...); }
"""
INTS = {"unsigned char": ("uint8_t", 1), "signed char": ("int8_t", 1), "char": ("int8_t", 1), "short": ("int16_t", 2),
        "unsigned short": ("uint16_t", 2), "int": ("int32_t", 4), "unsigned int": ("uint32_t", 4), "long long": ("int64_t", 8),
        "unsigned long long": ("uint64_t", 8), "int64_t": ("int64_t", 8), "uint64_t": ("uint64_t", 8), "int32_t": ("int32_t", 4),
        "uint32_t": ("uint32_t", 4), "intptr_t": ("int64_t", 8), "uintptr_t": ("uint64_t", 8), "size_t": ("uint64_t", 8)}
CLASS8 = {"CSteamID", "CGameID"}
FNTYPES = {"SteamAPIWarningMessageHook_t", "SteamAPI_CheckCallbackRegistered_t", "SteamAPI_PostAPIResultInProcess_t"}
BLOBS = set()
SKIP = {"SteamDatagramHostedAddress", "SteamDatagramGameCoordinatorServerLogin"}
ALIAS = {("SteamNetworkingConfigValue_t", "m_int64"): "m_val"}


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        sys.exit(f"{' '.join(cmd)} failed:\n{r.stderr[:4000]}")
    return r.stdout


class Gen:
    def __init__(self, sdk):
        self.sdk = sdk
        self.api = json.load(open(os.path.join(sdk, "steam_api.json")))
        self.typedefs = {t["typedef"]: t["type"] for t in self.api["typedefs"]}
        self.enums = {e["enumname"] for e in self.api["enums"]}
        for coll in ("interfaces", "structs", "callback_structs"):
            for s in self.api[coll]:
                for e in s.get("enums", []):
                    self.enums.add(e.get("fqname", e["enumname"]))
                    self.enums.add(e["enumname"])
        self.structs = {s["struct"]: s for s in self.api["structs"] + self.api["callback_structs"] if s["struct"] not in SKIP}
        for s in self.structs.values():
            for f in s["fields"]:
                f["fieldname"] = ALIAS.get((s["struct"], f["fieldname"]), f["fieldname"])
        self.ifaces = {i["classname"]: i for i in self.api["interfaces"]}

    def resolve(self, t):
        t = t.strip()
        while t in self.typedefs:
            t = self.typedefs[t].strip()
        return t

    def dump_layouts(self, tmp):
        lines = ["#include <stdio.h>", "#include <stddef.h>", "#define private public", "#define protected public"]
        lines += [f'#include "{h}"' for h in HEADERS]
        lines.append("#define S(T) printf(\"S %s %zu %zu\\n\", #T, sizeof(T), alignof(T));")
        lines.append("#define F(T, f) printf(\"F %s %s %zu %zu\\n\", #T, #f, offsetof(T, f), sizeof(((T*)0)->f));")
        lines.append("int main() {")
        lines.append("S(CallbackMsg_t) F(CallbackMsg_t, m_hSteamUser) F(CallbackMsg_t, m_iCallback) F(CallbackMsg_t, m_pubParam) F(CallbackMsg_t, m_cubParam)")
        lines.append("S(CCallbackBase) F(CCallbackBase, m_nCallbackFlags) F(CCallbackBase, m_iCallback)")
        for name, s in self.structs.items():
            lines.append(f"S({name})")
            for f in s["fields"]:
                lines.append(f"F({name}, {f['fieldname']})")
        lines.append("return 0; }")
        src = os.path.join(tmp, "lay.cpp")
        open(src, "w").write("\n".join(lines) + "\n")
        out = {}
        for pack in ("small", "large"):
            inc = os.path.join(tmp, pack)
            shutil.copytree(self.sdk, inc)
            if pack == "large":
                p = os.path.join(inc, "steamclientpublic.h")
                t = open(p).read()
                k = "#if defined(__linux__) || defined(__APPLE__) || defined(__FreeBSD__)\n// The 32-bit"
                if k not in t:
                    sys.exit("steamclientpublic.h packing selector not found")
                open(p, "w").write(t.replace(k, "#if 0\n// The 32-bit"))
            exe = os.path.join(tmp, "lay_" + pack)
            run(["clang++", "-std=c++17", "-w", "-I", inc, src, "-o", exe])
            lay = {}
            for ln in run([exe]).splitlines():
                p = ln.split()
                if p[0] == "S":
                    lay.setdefault(p[1], {"fields": {}})["size"] = int(p[2])
                    lay[p[1]]["align"] = int(p[3])
                else:
                    lay[p[1]]["fields"][p[2]] = (int(p[3]), int(p[4]))
            out[pack] = lay
        return out

    def dump_abi(self, tmp):
        stub = os.path.join(tmp, "stub")
        os.makedirs(stub)
        open(os.path.join(stub, "c.h"), "w").write(STUB)
        for h in ("string.h", "stdio.h", "stdlib.h", "stddef.h", "assert.h"):
            open(os.path.join(stub, h), "w").write('#include "c.h"\n')
        lines = [f'#include "{h}"' for h in HEADERS]
        classes = list(self.ifaces) + ["CCallbackBase"]
        for i, c in enumerate(classes):
            lines.append(f"struct Y{i} : {c} {{ Y{i}(); }}; Y{i}::Y{i}() {{}}")
        lines += [f"int z{i} = sizeof({n});" for i, n in enumerate(self.structs)]
        src = os.path.join(tmp, "abi.cpp")
        open(src, "w").write("\n".join(lines) + "\n")
        dump = ["-Xclang", "-fdump-vtable-layouts", "-Xclang", "-fdump-record-layouts", "-c", "-o", os.devnull, src, "-w"]
        win = run(["clang++", "-target", "x86_64-pc-windows-msvc", "-ffreestanding", "-I", stub, "-I", self.sdk] + dump)
        mac = run(["clang++", "-target", "arm64-apple-macos11", "-I", self.sdk] + dump)
        msvc = {}
        for m in re.finditer(r"VFTable indices for '(\w+)' \(\d+ entries\)\.\n((?:\s+\d+ \| .*\n)+)", win):
            msvc[m.group(1)] = {re.sub(r"\s*\[pure\]$", "", l.split("|", 1)[1].strip()): int(l.split("|")[0]) for l in m.group(2).splitlines()}
        itan = {}
        for m in re.finditer(r"Vtable for 'Y(\d+)' \(\d+ entries\)\.\n((?:.*\n)+?)\n", mac):
            c = classes[int(m.group(1))]
            ents = [re.sub(r"\s*\[pure\]$", "", l.split("|", 1)[1].strip()) for l in m.group(2).splitlines() if re.match(r"\s+\d+ \|", l)]
            itan[c] = [e for e in ents if "::" in e and "RTTI" not in e and "offset_to_top" not in e]
        sizes = {}
        for m in re.finditer(r"\*\*\* Dumping AST Record Layout\n\s+0 \| (?:struct|class|union) ([\w:]+)\n(?:.*\n)*?\s+\| \[sizeof=(\d+)", win):
            sizes[m.group(1)] = int(m.group(2))
        return msvc, itan, sizes

    def spans(self, lay, name, gbase=0, nbase=0, out=None):
        out = [] if out is None else out
        g, n = lay["large"][name], lay["small"][name]
        for f in self.structs[name]["fields"]:
            go, gs = g["fields"][f["fieldname"]]
            no, ns = n["fields"][f["fieldname"]]
            t = self.resolve(f["fieldtype"])
            m = re.match(r"(.*?)\s*\[(\d+)\]$", t)
            base, cnt = (self.resolve(m.group(1)), int(m.group(2))) if m else (t, 1)
            if base in self.structs and self.differs(lay, base):
                es, ns_ = lay["large"][base]["size"], lay["small"][base]["size"]
                for k in range(cnt):
                    self.spans(lay, base, gbase + go + k * es, nbase + no + k * ns_, out)
            elif gs != ns:
                sys.exit(f"{name}.{f['fieldname']} size differs")
            else:
                out.append([gbase + go, nbase + no, gs])
        merged = []
        for s in sorted(out, key=lambda s: s[1]):
            if merged and merged[-1][0] + merged[-1][2] == s[0] and merged[-1][1] + merged[-1][2] == s[1]:
                merged[-1][2] += s[2]
            else:
                merged.append(list(s))
        return merged

    def differs(self, lay, name):
        g, n = lay["large"][name], lay["small"][name]
        return g["size"] != n["size"] or any(g["fields"][k][0] != n["fields"][k][0] for k in g["fields"])

    def ptype(self, t):
        t = t.strip()
        if t == "void":
            return ("v", "void", None)
        if "(*)" in t:
            return ("fn", "void*", None)
        if t.endswith("*") or t.endswith("&"):
            base = re.sub(r"^const\s+", "", t[:-1].strip()).strip()
            const = t.startswith("const ")
            base = self.resolve(base)
            if "(*)" in base:
                return ("p", "void*", None)
            if base.endswith("*"):
                return ("p", "void*", None)
            if base in self.ifaces:
                return ("ip", "void*", (base, const))
            if base in self.structs:
                return ("sp", "void*", (base, const))
            return ("p", "void*", None)
        r = self.resolve(t)
        if r in FNTYPES:
            return ("fn", "void*", None)
        if "(*)" in r or r.endswith("*"):
            return ("fn" if "(*)" in r else "p", "void*", None)
        if r == "bool":
            return ("b", "_Bool", None)
        if r == "float":
            return ("f", "float", None)
        if r == "double":
            return ("d", "double", None)
        if r in INTS:
            c, s = INTS[r]
            return ("q" if s == 8 else "i", c, None)
        if r in self.enums or t in self.enums or r.split("::")[-1] in self.enums:
            return ("i", "int32_t", None)
        if r in CLASS8:
            return ("c8", "uint64_t", r)
        if r in self.structs:
            return ("s", None, r)
        sys.exit(f"unknown type {t!r} -> {r!r}")


def fmt_spans(sp):
    return ", ".join(f"{{{g}, {n}, {l}}}" for g, n, l in sp)


def main(sdk, outpath):
    g = Gen(sdk)
    tmp = tempfile.mkdtemp()
    try:
        lay = g.dump_layouts(tmp)
        msvc, itan, msizes = g.dump_abi(tmp)
    finally:
        shutil.rmtree(tmp)
    for name in g.structs:
        if msizes.get(name, lay["large"][name]["size"]) != lay["large"][name]["size"]:
            sys.exit(f"{name}: pack-8 size {lay['large'][name]['size']} != MSVC {msizes[name]}")
    cb = lay["large"]["CCallbackBase"]["fields"], lay["small"]["CCallbackBase"]["fields"]
    if cb[0] != cb[1] or cb[0]["m_nCallbackFlags"][0] != 8 or cb[0]["m_iCallback"][0] != 12:
        sys.exit("CCallbackBase layout unexpected")
    cbm = msvc["CCallbackBase"]
    cbi = itan["CCallbackBase"]
    if cbi != ["void CCallbackBase::Run(void *)", "void CCallbackBase::Run(void *, bool, SteamAPICall_t)", "int CCallbackBase::GetCallbackSizeBytes()"]:
        sys.exit(f"CCallbackBase Itanium vtable unexpected: {cbi}")

    names = sorted(g.structs)
    lidx = {n: i for i, n in enumerate(names)}
    out = ['#include "host.h"', "#include <string.h>", '#include "steam_gen.h"', ""]
    out.append(f"const int y0s_cb_run1 = {cbm['void CCallbackBase::Run(void *)']}, y0s_cb_run3 = {cbm['void CCallbackBase::Run(void *, bool, SteamAPICall_t)']}, y0s_cb_size = {cbm['int CCallbackBase::GetCallbackSizeBytes()']};")
    cm = lay["large"]["CallbackMsg_t"], lay["small"]["CallbackMsg_t"]
    out.append("const uint16_t y0s_cbmsg[2][5] = { {" + ", ".join(str(cm[0]["fields"][f][0]) for f in ("m_hSteamUser", "m_iCallback", "m_pubParam", "m_cubParam")) + f", {cm[0]['size']}}}, {{" +
               ", ".join(str(cm[1]["fields"][f][0]) for f in ("m_hSteamUser", "m_iCallback", "m_pubParam", "m_cubParam")) + f", {cm[1]['size']}}} }};")
    ndiff = 0
    for n in names:
        if g.differs(lay, n):
            ndiff += 1
            out.append(f"static const y0s_span sp_{lidx[n]}[] = {{ {fmt_spans(g.spans(lay, n))} }};")
    out.append("const y0s_layout y0s_layouts[] = {")
    for n in names:
        sp = f"sp_{lidx[n]}, sizeof sp_{lidx[n]} / sizeof *sp_{lidx[n]}" if g.differs(lay, n) else "NULL, 0"
        out.append(f"    {{ \"{n}\", {lay['large'][n]['size']}, {lay['small'][n]['size']}, {sp} }},")
    out.append("};")
    out.append(f"const int y0s_nlayouts = {len(names)};")
    out.append("const y0s_callback y0s_callbacks[] = {")
    for s in sorted(g.api["callback_structs"], key=lambda s: s["callback_id"]):
        out.append(f"    {{ {s['callback_id']}, {lidx[s['struct']]} }},")
    out.append("};")
    out.append(f"const int y0s_ncallbacks = {len(g.api['callback_structs'])};")
    out.append("")

    iface_names = list(g.ifaces)
    iidx = {n: i for i, n in enumerate(iface_names)}
    flat_rows, unsupported, nslots, skipped = [], 0, {}, []
    for ci, cname in enumerate(iface_names):
        iface = g.ifaces[cname]
        meths = iface["methods"]
        sigs = itan[cname]
        gv = [None] * len(msvc[cname])
        for sig, j in msvc[cname].items():
            if "~" in sig:
                gv[j] = "dtor"
                out += [f"static void sv_{ci}_dtor(y0_ctx* c) {{ y0s_warn(\"guest destroyed {cname} interface object, ignored\"); RET(c, c->rcx); }}"]
        mi = 0
        for k, sig in enumerate(sigs):
            if "~" in sig:
                continue
            j = msvc[cname][sig]
            gv[j] = k
            nm = re.search(r"::(\w+)\(", sig).group(1)
            later = [x for x in range(mi, len(meths)) if meths[x]["methodname"] == nm]
            if not later:
                out += emit_private(ci, k, sig)
                continue
            skipped += [meths[x]["methodname_flat"] for x in range(mi, later[0])]
            m = meths[later[0]]
            mi = later[0] + 1
            if cname.endswith("Response"):
                out += emit_proxy(g, lay, lidx, ci, cname, m, k, j)
                continue
            for flat in (0, 1):
                body, ok = emit_method(g, lay, lidx, iidx, cname, m, k, flat)
                unsupported += not ok and flat == 0
                out += body
            flat_rows.append((m["methodname_flat"], f"sf_{ci}_{k}"))
        skipped += [x["methodname_flat"] for x in meths[mi:]]
        if cname.endswith("Response"):
            out.append(f"static const void* const pv_{ci}[] = {{ " + ", ".join(f"(const void*)np_{ci}_{k}" for k in range(len(sigs))) + " };")
            nslots[cname] = len(sigs)
            continue
        nslots[cname] = len(sigs)
        out.append(f"static const y0_hostfn vt_{ci}[] = {{ " + ", ".join(f"sv_{ci}_{k}" for k in gv) + " };")
    blobs = [f"typedef struct {{ uint8_t b[{n}]; }} y0s_b{n};" for n in sorted(BLOBS)]
    out[4:4] = blobs
    out.append("const y0s_iface y0s_ifaces[] = {")
    for ci, cname in enumerate(iface_names):
        i = g.ifaces[cname]
        ver = i.get("version_string") or ("SteamClient020" if cname == "ISteamClient" else "")
        out.append(f"    {{ \"{cname}\", \"{ver}\", {nslots[cname]}, {'NULL' if cname.endswith('Response') else f'vt_{ci}'}, {int(cname.endswith('Response'))}, {f'pv_{ci}' if cname.endswith('Response') else 'NULL'} }},")
    out.append("};")
    out.append(f"const int y0s_nifaces = {len(iface_names)};")
    out.append("const y0s_flat y0s_flats[] = {")
    out += [f"    {{ \"{n}\", {f} }}," for n, f in sorted(flat_rows)]
    for cname in iface_names:
        for a in g.ifaces[cname].get("accessors", []):
            out.append(f"    {{ \"{a['name_flat']}\", NULL, {iidx[cname]}, \"{a['kind']}\" }},")
    out.append("};")
    out.append("const int y0s_nflats = sizeof y0s_flats / sizeof *y0s_flats;")
    open(outpath, "w").write("\n".join(out) + "\n")
    print(f"{len(names)} structs ({ndiff} differ), {len(g.api['callback_structs'])} callbacks, {len(iface_names)} interfaces, {len(flat_rows)} methods, {unsupported} with unsupported arguments, not virtual: {' '.join(skipped)}")


def emit_private(ci, k, sig):
    if sig.endswith("()"):
        return [f"static void sv_{ci}_{k}(y0_ctx* c) {{", f"    void* self = y0s_self(c->rcx);",
                f"    RET(c, ((uint64_t (*)(void*))y0s_vt(self, {k}))(self));", "}"]
    return [f"static void sv_{ci}_{k}(y0_ctx* c) {{", f"    y0s_warn(\"private method {sig} is not bridged, returning 0\");", "    RET(c, 0);", "}"]


def emit_proxy(g, lay, lidx, ci, cname, m, k, j):
    params = [g.ptype(p["paramtype"]) + (p,) for p in m["params"]]
    rk, rc, rx = g.ptype(m["returntype"])
    if rk != "v":
        sys.exit(f"{cname}::{m['methodname']} returns a value")
    decl, pre, args, fmask = [], [], [], 0
    for i, (kind, ctype, extra, p) in enumerate(params):
        if kind == "sp":
            decl.append(f"void* a{i}")
            if g.differs(lay, extra[0]):
                pre.append(f"    uint8_t b{i}[{lay['large'][extra[0]]['size']}]; y0s_n2g({lidx[extra[0]]}, b{i}, a{i});")
                args.append(f"(uint64_t)b{i}")
            else:
                args.append(f"(uint64_t)a{i}")
        elif kind in ("f", "d"):
            decl.append(f"{ctype} a{i}")
            pre.append(f"    uint64_t v{i} = 0; memcpy(&v{i}, &a{i}, sizeof a{i});")
            args.append(f"v{i}")
            fmask |= 1 << (i + 1)
        elif kind in ("i", "q", "b", "p", "c8"):
            decl.append(f"{ctype} a{i}")
            args.append(f"(uint64_t)a{i}")
        else:
            sys.exit(f"{cname}::{m['methodname']} parameter kind {kind}")
    lines = [f"static void np_{ci}_{k}({', '.join(['void* self'] + decl)}) {{"] + pre
    lines.append(f"    uint64_t a[] = {{ {', '.join(['0'] + args)} }};")
    lines.append(f"    y0s_guest_vcall(self, {j}, {len(args) + 1}, a, {fmask});")
    lines.append("}")
    return lines


def emit_method(g, lay, lidx, iidx, cname, m, k, flat):
    ci = iidx[cname]
    rk, rc, rx = g.ptype(m["returntype"])
    params = [g.ptype(p["paramtype"]) + (p,) for p in m["params"]]
    ret_struct = rk == "s" or (rk == "c8" and not flat)
    rsize = 8 if rk == "c8" else lay["large"][rx]["size"] if rk == "s" else 0
    sret = ret_struct and (not flat or rsize not in (1, 2, 4, 8))
    selfpos = 1 if sret and flat else 0
    pos = 2 if sret else 1
    name = f"{cname}::{m['methodname']}"
    lines = [f"static void s{'f' if flat else 'v'}_{ci}_{k}(y0_ctx* c) {{"]
    lines.append(f"    void* self = y0s_self(ARG(c, {selfpos}));")
    if sret:
        lines.append(f"    uint64_t ret = ARG(c, {1 - selfpos});")
    args, ctypes, post, ok = [], [], [], True
    for i, (kind, ctype, extra, p) in enumerate(params):
        a = f"a{i}"
        q = pos + i
        if kind in ("f", "d"):
            lane = "f" if kind == "f" else "g"
            src = f"&c->xmm[{q}].{lane}[0]" if q < 4 else f"(void*)(c->rsp + {8 + 8 * q})"
            lines.append(f"    {ctype} {a}; memcpy(&{a}, {src}, sizeof {a});")
            args.append(a)
            ctypes.append(ctype)
        elif kind == "fn":
            lines.append(f"    void* {a} = y0s_fnptr(\"{p['paramtype'].strip()}\", \"{name}\", ARG(c, {q}));")
            args.append(a)
            ctypes.append("void*")
        elif kind == "ip":
            if extra[0].endswith("Response"):
                lines.append(f"    void* {a} = y0s_proxy({iidx[extra[0]]}, ARG(c, {q}));")
            else:
                lines.append(f"    void* {a} = y0s_self(ARG(c, {q}));")
            args.append(a)
            ctypes.append("void*")
        elif kind == "sp" and g.differs(lay, extra[0]):
            st, const = extra
            li = lidx[st]
            cnt = p.get("array_count") or p.get("out_array_count")
            if p.get("out_array_call") or (cnt and cnt not in [x[3]["paramname"] for x in params]):
                lines.append(f"    y0s_warn(\"{name} array argument {p['paramname']} of {st} needs layout conversion with a call-derived count; passing guest layout\");")
                args.append(f"(void*)ARG(c, {q})")
                ctypes.append("void*")
                ok = False
                continue
            if cnt:
                ci2 = [x[3]["paramname"] for x in params].index(cnt)
                ck = params[ci2][0]
                if ck == "p":
                    nexpr = f"(ARG(c, {pos + ci2}) ? *(uint32_t*)ARG(c, {pos + ci2}) : 0)"
                else:
                    nexpr = f"(uint32_t)ARG(c, {pos + ci2})"
            else:
                nexpr = "1"
            lines.append(f"    uint64_t g{i} = ARG(c, {q}); uint32_t n{i} = g{i} ? {nexpr} : 0; void* {a} = y0s_in({li}, g{i}, n{i});")
            if not const:
                post.append(f"    y0s_out({li}, g{i}, {a}, n{i});")
            else:
                post.append(f"    y0s_free({a});")
            args.append(a)
            ctypes.append("void*")
        elif kind == "s":
            gs, ns = lay["large"][extra]["size"], lay["small"][extra]["size"]
            st = f"y0s_b{ns}"
            BLOBS.add(ns)
            src = f"&r{i}" if gs in (1, 2, 4, 8) else f"(const void*)r{i}"
            lines.append(f"    uint64_t r{i} = ARG(c, {q}); {st} {a}; y0s_g2n({lidx[extra]}, &{a}, {src});")
            args.append(a)
            ctypes.append(st)
        else:
            cast = ctype if kind != "b" else "_Bool"
            if kind == "b":
                lines.append(f"    _Bool {a} = (uint8_t)ARG(c, {q}) != 0;")
            elif kind in ("p", "sp", "q", "c8"):
                lines.append(f"    {ctype} {a} = ({ctype})ARG(c, {q});")
            else:
                lines.append(f"    {ctype} {a} = ({ctype})ARG(c, {q});")
            args.append(a)
            ctypes.append(cast)
    if name in ("ISteamUtils::GetAPICallResult",):
        lines.append(f"    _Bool r = y0s_api_call_result(self, {k}, a0, (uint64_t)a1, a2, a3, a4);")
        lines.append("    RET(c, r);")
        lines.append("}")
        return lines, ok
    if rk == "s":
        nsz = lay["small"][rx]["size"]
        rtype = f"y0s_b{nsz}"
        BLOBS.add(nsz)
    elif rk in ("v",):
        rtype = "void"
    elif rk in ("p", "ip", "sp", "fn"):
        rtype = "void*"
    else:
        rtype = rc
    proto = ", ".join(["void*"] + ctypes)
    call = f"(({rtype} (*)({proto}))y0s_vt(self, {k}))({', '.join(['self'] + args)})"
    if rk == "v":
        lines.append(f"    {call};")
    else:
        lines.append(f"    {rtype} r = {call};")
    lines += post
    if rk == "v":
        pass
    elif rk in ("f", "d"):
        lines.append("    memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);")
    elif rk == "s":
        li = lidx[rx]
        if sret:
            lines.append(f"    y0s_n2g({li}, (void*)ret, &r);")
            lines.append("    RET(c, ret);")
        else:
            lines.append(f"    uint64_t v = 0; y0s_n2g({li}, &v, &r); RET(c, v);")
    elif rk == "c8":
        if sret:
            lines.append("    memcpy((void*)ret, &r, 8);")
            lines.append("    RET(c, ret);")
        else:
            lines.append("    RET(c, r);")
    elif rk == "ip":
        if flat:
            lines.append("    RET(c, r);")
        else:
            lines.append(f"    RET(c, y0s_wrap({iidx[rx[0]]}, r));")
    elif rk == "sp" and g.differs(lay, rx[0]):
        lines.append(f"    RET(c, y0s_ret_struct({lidx[rx[0]]}, r));")
    elif rk == "p" and m["returntype"].strip() == "void *" and m["methodname"] == "GetISteamGenericInterface" and not flat:
        lines.append(f"    RET(c, y0s_wrap_ver(a2, r));")
    elif rk == "b":
        lines.append("    RET(c, (uint8_t)r);")
    else:
        lines.append("    RET(c, (uint64_t)r);" if rk in ("q", "p", "sp", "fn") else "    RET(c, (uint64_t)(uint32_t)r);")
    lines.append("}")
    return lines, ok


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: gen_steam.py <steamworks sdk public/steam dir> <out.c>")
    main(sys.argv[1], sys.argv[2])
