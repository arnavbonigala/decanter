import sys
import xml.etree.ElementTree as ET

I32 = {"GLenum": "uint32_t", "GLuint": "uint32_t", "GLbitfield": "uint32_t", "GLint": "int32_t", "GLsizei": "int32_t",
       "GLfixed": "int32_t", "GLclampx": "int32_t"}
SMALL = {"GLboolean": "uint8_t", "GLubyte": "uint8_t", "GLbyte": "int8_t", "GLshort": "int16_t", "GLushort": "uint16_t",
         "GLhalfNV": "uint16_t"}
WIDE = {"GLint64": "int64_t", "GLint64EXT": "int64_t", "GLuint64": "uint64_t", "GLuint64EXT": "uint64_t",
        "GLintptr": "intptr_t", "GLintptrARB": "intptr_t", "GLsizeiptr": "intptr_t", "GLsizeiptrARB": "intptr_t",
        "GLvdpauSurfaceNV": "intptr_t", "GLsync": "uintptr_t", "GLeglImageOES": "uintptr_t", "GLeglClientBufferEXT": "uintptr_t",
        "GLDEBUGPROC": "uintptr_t", "GLDEBUGPROCARB": "uintptr_t", "GLDEBUGPROCKHR": "uintptr_t", "GLDEBUGPROCAMD": "uintptr_t",
        "GLVULKANPROCNV": "uintptr_t", "GLhandleARB": "uintptr_t"}
FLOATS = {"GLfloat": ("float", "f"), "GLclampf": ("float", "f"), "GLdouble": ("double", "g"), "GLclampd": ("double", "g")}


def ctype(text, base):
    if "*" in text:
        return "uintptr_t"
    if base in FLOATS:
        return FLOATS[base][0]
    for t in (I32, SMALL, WIDE):
        if base in t:
            return t[base]
    if base == "void" or text == "void":
        return "void"
    raise SystemExit(f"gen_gl: unknown type {text!r}")


def main(xml, outpath):
    root = ET.parse(xml).getroot()
    want, legacy = set(), set()
    for f in root.findall("feature"):
        if f.get("api") != "gl":
            continue
        for r in f.findall("require"):
            for c in r.findall("command"):
                want.add(c.get("name"))
                if f.get("number") in ("1.0", "1.1"):
                    legacy.add(c.get("name"))
    for e in root.find("extensions"):
        if not {"gl", "glcore"} & set((e.get("supported") or "").split("|")):
            continue
        for r in e.findall("require"):
            if r.get("api") not in (None, "gl"):
                continue
            for c in r.findall("command"):
                want.add(c.get("name"))
    cmds = {}
    for c in root.find("commands"):
        proto = c.find("proto")
        name = proto.find("name").text
        if name not in want:
            continue
        rtext = "".join(proto.itertext()).rsplit(name, 1)[0].strip()
        pt = proto.find("ptype")
        rbase = pt.text if pt is not None else rtext
        ret = ctype(rtext, rbase)
        params = []
        for p in c.findall("param"):
            t = p.find("ptype")
            text = "".join(p.itertext()).rsplit(p.find("name").text, 1)[0]
            params.append((ctype(text, t.text if t is not None else text.strip()), t.text if t is not None else ""))
        a = c.find("alias")
        cmds[name] = (ret, params, a.get("name") if a is not None else None, rbase == "GLhandleARB")
    out = ['#include "../../host/host.h"', "#include <string.h>", "void* y0gl_resolve(const char* name, const char* alias);", ""]
    names = sorted(cmds)
    for n in names:
        ret, params, alias, handle = cmds[n]
        body, args = [], []
        for i, (ty, base) in enumerate(params):
            if base in FLOATS and ty != "uintptr_t":
                lane = FLOATS[base][1]
                src = f"&c->xmm[{i}].{lane}[0]" if i < 4 else f"(void*)(c->rsp + {8 + 8 * i})"
                body.append(f"    {ty} a{i}; memcpy(&a{i}, {src}, sizeof a{i});")
                args.append(f"a{i}")
            elif base == "GLhandleARB" and ty == "uintptr_t":
                args.append(f"(uintptr_t)(uint32_t)ARG(c, {i})")
            else:
                args.append(f"({ty})ARG(c, {i})")
        sig = ", ".join(t for t, _ in params) or "void"
        al = f'"{alias}"' if alias else "NULL"
        out.append(f"__attribute__((weak)) void y0gl_{n}(y0_ctx* c) {{")
        out.append(f"    static {ret} (*p)({sig});")
        out.append(f'    if (!p && !(p = y0gl_resolve("{n}", {al}))) y0_fatal("opengl: {n} unavailable");')
        out += body
        call = f"p({', '.join(args)})"
        if ret == "void":
            out.append(f"    {call};")
        elif ret in ("float", "double"):
            out.append(f"    {ret} r = {call}; memset(&c->xmm[0], 0, 16); memcpy(&c->xmm[0], &r, sizeof r);")
        else:
            out.append(f"    RET(c, (uint64_t){'(uint32_t)' if handle else ''}{call});")
        out.append("}")
    out.append("const y0_export y0_gl_exports[] = {")
    out += [f'    {{ "{"opengl32" if n in legacy else "y0gl"}", "{n}", y0gl_{n} }},' for n in names]
    out.append("};")
    out.append("const size_t y0_gl_nexports = sizeof y0_gl_exports / sizeof *y0_gl_exports;")
    out.append("const char* const y0gl_aliases[][2] = {")
    out += [f'    {{ "{n}", "{cmds[n][2]}" }},' for n in names if cmds[n][2]]
    out.append("    { NULL, NULL },")
    out.append("};")
    open(outpath, "w").write("\n".join(out) + "\n")
    print(f"{len(names)} opengl entry points, {len(legacy)} exported by opengl32")


if __name__ == "__main__":
    main(*sys.argv[1:])
