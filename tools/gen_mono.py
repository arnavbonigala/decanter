import glob
import os
import re
import sys

W64 = {"gpointer", "gconstpointer", "size_t", "gsize", "gssize", "ssize_t", "intptr_t", "uintptr_t", "gint64", "guint64", "int64_t", "uint64_t",
       "gintptr", "guintptr", "mono_array_size_t", "MonoGCHandle", "uint64", "int64", "mono_array_lower_bound_t"}
S32 = {"int", "gint", "gint32", "int32_t", "gboolean", "mono_bool", "signed"}
U32 = {"guint32", "guint", "uint32_t", "gunichar", "mono_unichar4", "unsigned"}
S16 = {"gint16", "int16_t", "short"}
U16 = {"guint16", "uint16_t", "gunichar2", "mono_unichar2"}
S8 = {"gint8", "int8_t", "char", "gchar"}
U8 = {"guint8", "uint8_t", "MonoBoolean", "guchar"}
LONG = {"glong", "long"}
ULONG = {"gulong"}
KEYWORDS = {"const", "volatile", "struct", "enum", "MONO_RT_EXTERNAL_ONLY", "MONO_API", "MONO_RT_MANAGED_ATTR", "extern", "static", "inline", "G_GNUC_UNUSED", "MONO_LLVM_INTERNAL", "MONO_PROFILER_API", "MONO_COMPONENT_API", "MONO_API_DATA"}


def strip(src):
    src = re.sub(r"/\*.*?\*/", " ", src, flags=re.S)
    src = re.sub(r"//[^\n]*", " ", src)
    src = re.sub(r"^\s*#[^\n]*(\\\n[^\n]*)*", " ", src, flags=re.M)
    return src


def collect(files):
    text = "\n".join(strip(open(f, errors="ignore").read()) for f in files)
    enums, ptrs, structs, cbs = set(), set(), set(), {}
    for m in re.finditer(r"typedef\s+enum\s*\w*\s*\{[^}]*\}\s*(\w+)\s*;", text):
        enums.add(m.group(1))
    for m in re.finditer(r"typedef\s+enum\s+\w+\s+(\w+)\s*;", text):
        enums.add(m.group(1))
    for m in re.finditer(r"typedef\s+(?:const\s+)?(?:struct\s+)?\w+\s*\*\s*(\w+)\s*;", text):
        ptrs.add(m.group(1))
    for m in re.finditer(r"typedef\s+struct\s+\w+\s+(\w+)\s*;", text):
        structs.add(m.group(1))
    for m in re.finditer(r"typedef\s+([\w\s\*]+?)\s*\(\s*\*\s*(\w+)\s*\)\s*\(([^;]*?)\)\s*;", text):
        cbs[m.group(2)] = (m.group(1).strip(), m.group(3))
    for m in re.finditer(r"typedef\s+(\w+)\s+(\w+)\s*;", text):
        a, b = m.group(1), m.group(2)
        if a in W64 or a in ptrs:
            W64.add(b)
        elif a in U32:
            U32.add(b)
        elif a in S32 or a in enums:
            S32.add(b)
        elif a in U8:
            U8.add(b)
        elif a in U16:
            U16.add(b)
    protos = {}
    pat = re.compile(r"(?:^|(?<=[;}{]))\s*([A-Za-z_][\w\s\*]*?)[\s\*]+\**\s*\b((?:unity_)?mono_\w+)\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*(?:MONO_\w+(?:\([^)]*\))?\s*)*([;{])", re.S)
    for m in pat.finditer(text):
        ret, name, args = m.group(1), m.group(2), m.group(3)
        star = text[m.start(1):m.start(2)].count("*")
        ret = " ".join(t for t in ret.split() if t not in KEYWORDS)
        if not ret or ret in ("return", "else", "if", "case") or "=" in ret:
            continue
        if name not in protos or m.group(4) == ";":
            protos[name] = (ret + " *" * star, " ".join(args.split()))
    return protos, enums, ptrs, structs, cbs


def classify(t, enums, ptrs, structs, cbs):
    t = t.strip()
    if "(" in t:
        return "P", None
    if "*" in t:
        return "P", None
    toks = [x for x in t.split() if x not in KEYWORDS]
    if not toks or toks == ["void"]:
        return "v", None
    if len(toks) >= 2 and toks[-1] not in S32 | U32 | S16 | U16 | S8 | U8 | LONG and toks[-2] not in ("unsigned", "signed"):
        toks = toks[:-1]
    ty = toks[-1] if toks[0] not in ("unsigned", "signed") or len(toks) == 1 else " ".join(toks)
    if ty.startswith("unsigned "):
        base = ty.split()[1]
        return {"int": "u32", "char": "u8", "short": "u16", "long": "ul"}.get(base, "u32"), None
    if ty in ("double",):
        return "d", None
    if ty in ("float",):
        return "f", None
    if ty in cbs:
        return "cb", ty
    if ty in W64 or ty in ptrs:
        return "P", None
    if ty in LONG:
        return "l", None
    if ty in ULONG:
        return "ul", None
    if ty in U32:
        return "u32", None
    if ty in S32 or ty in enums:
        return "s32", None
    if ty in U16:
        return "u16", None
    if ty in S16:
        return "s16", None
    if ty in U8:
        return "u8", None
    if ty in S8:
        return "s8", None
    if ty in structs:
        return "struct", ty
    return "P", None


CT = {"P": "uint64_t", "s32": "int32_t", "u32": "uint32_t", "s16": "int16_t", "u16": "uint16_t", "s8": "int8_t", "u8": "uint8_t",
      "l": "long", "ul": "unsigned long", "d": "double", "f": "float", "cb": "uint64_t"}


def split_args(a):
    if a in ("", "void"):
        return []
    out, depth, cur = [], 0, ""
    for ch in a:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    out.append(cur)
    return [x.strip() for x in out]


def cb_sig(name, cbs, info):
    ret, args = cbs[name]
    rk, _ = classify(ret, *info)
    ks = []
    for a in split_args(args):
        if a == "...":
            return None
        k, _ = classify(a, *info)
        if k in ("struct", "cb"):
            k = "P"
        ks.append(k)
    return rk, ks


def sigchar(k):
    return {"f": "f", "d": "d", "v": "v"}.get(k, "i")


OVERRIDE = {"mono_add_internal_call", "mono_dl_fallback_register", "mono_set_assemblies_path_null_separated"}


STUBS = {"mono_gc_set_heap_validate_frequency", "mono_gc_set_heap_verifier_callback",
         "mono_unity_lock_dynamic_function_access_tables64", "mono_unity_unlock_dynamic_function_access_tables64"}


def exported(dylib):
    import subprocess
    out = subprocess.run(["nm", "-gU", dylib], capture_output=True, text=True, check=True).stdout
    return {ln.split()[-1][1:] for ln in out.splitlines() if ln.split() and ln.split()[-1].startswith("_")}


def main(src_dir, out_path, dylib):
    files = glob.glob(os.path.join(src_dir, "**", "*.h"), recursive=True) + glob.glob(os.path.join(src_dir, "**", "*.c"), recursive=True)
    protos, enums, ptrs, structs, cbs = collect(files)
    have = exported(dylib)
    protos = {k: v for k, v in protos.items() if k in have}
    info = (enums, ptrs, structs, cbs)
    lines = ['#include "mono_bridge.h"', ""]
    rows = []
    skipped = []
    for i, name in enumerate(sorted(protos)):
        if name in OVERRIDE or name in STUBS:
            lines.append(f"void m_{name}(y0_ctx* c);")
            rows.append(name)
            continue
        ret, args = protos[name]
        rk, _ = classify(ret, *info)
        params = split_args(args)
        if any(p == "..." for p in params):
            skipped.append(name)
            continue
        ks, bad = [], False
        for p in params:
            k, extra = classify(p, *info)
            if k == "struct":
                bad = True
            ks.append((k, extra))
        if bad or rk in ("struct", "cb"):
            skipped.append(name)
            continue
        ctypes = [CT[k] for k, _ in ks]
        fty = f"{CT.get(rk, 'void') if rk != 'v' else 'void'} (*)({', '.join(ctypes) if ctypes else 'void'})"
        conv = []
        for j, (k, extra) in enumerate(ks):
            if k in ("f", "d"):
                src = f"(c)->xmm[{j}].{'f[0]' if k == 'f' else 'g[0]'}" if j < 4 else f"y0_mono_arg_{'f' if k == 'f' else 'd'}(c, {j})"
                conv.append(src)
                continue
            raw = f"ARG(c, {j})"
            if k == "cb":
                s = cb_sig(extra, cbs, info)
                if s is None:
                    conv.append(raw)
                else:
                    sig = sigchar(s[0]) + "".join(sigchar(x) for x in s[1])
                    conv.append(f'y0_mono_callback({raw}, "{sig}")')
            elif k == "l":
                conv.append(f"(long)(int32_t){raw}")
            elif k == "ul":
                conv.append(f"(unsigned long)(uint32_t){raw}")
            else:
                conv.append(f"({CT[k]}){raw}")
        call = f"(({fty})y0_mono_ptr[{len(rows)}])({', '.join(conv)})"
        if rk == "v":
            body = f"{call};"
        elif rk == "f":
            body = f"float r = {call}; memset(&c->xmm[0], 0, 16); c->xmm[0].f[0] = r;"
        elif rk == "d":
            body = f"double r = {call}; memset(&c->xmm[0], 0, 16); c->xmm[0].g[0] = r;"
        elif rk in ("l", "s32", "s16", "s8"):
            body = f"RET(c, (uint64_t)(int64_t)(int32_t){call});"
        else:
            body = f"RET(c, (uint64_t){call});"
        lines.append(f"static void m_{name}(y0_ctx* c) {{ y0_ctx* p = y0_mono_enter(c); {body} y0_tls_ctx = p; }}")
        rows.append(name)
    lines.append("")
    for name in sorted(STUBS - set(rows)):
        lines.append(f"void m_{name}(y0_ctx* c);")
        rows.append(name)
    lines.append(f"void* y0_mono_ptr[{len(rows)}];")
    lines.append("const char* const y0_mono_names[] = {")
    lines += [f'    "{name}",' for name in rows]
    lines.append("};")
    lines.append("const y0_export y0_mono_exports[] = {")
    lines += [f'    {{ "mono-2.0-bdwgc", "{name}", m_{name} }},' for name in rows]
    lines.append("};")
    lines.append(f"const size_t y0_mono_nexports = {len(rows)};")
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    open(out_path, "w").write("\n".join(lines) + "\n")
    print(f"{len(rows)} mono functions bridged, {len(skipped)} skipped (variadic or struct by value)")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3])
