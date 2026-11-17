import re, sys
import xml.etree.ElementTree as ET

EXTRA = ["vkCreateWin32SurfaceKHR", "vkGetPhysicalDeviceWin32PresentationSupportKHR"]


def main(xml, header, outpath):
    root = ET.parse(xml).getroot()
    hdr = open(header).read()
    have = set(re.findall(r"\bPFN_(vk\w+)\)", hdr))
    aggregates = {t.get("name") for t in root.find("types") if t.get("category") in ("struct", "union")}
    floats = {"float": "f", "double": "g"}
    cmds, aliases = {}, {}
    for c in root.find("commands"):
        if c.get("api") == "vulkansc":
            continue
        if c.get("alias"):
            aliases[c.get("name")] = c.get("alias")
            continue
        proto = c.find("proto")
        ret = "".join(proto.itertext()).rsplit(proto.find("name").text, 1)[0].strip()
        params = []
        for p in c.findall("param"):
            if p.get("api") == "vulkansc":
                continue
            t = p.find("type")
            ty = ((p.text or "") + t.text + (t.tail or "")).strip()
            if (p.find("name").tail or "").strip().startswith("["):
                ty += "*"
            params.append((ty, t.text))
        cmds[proto.find("name").text] = (ret, params)
    for a, t in aliases.items():
        cmds[a] = cmds[t]
    names = sorted(n for n in cmds if n in have)
    out = ["#include \"../../host/host.h\"", "#include <string.h>", "#define VK_NO_PROTOTYPES", "#include <vulkan/vulkan_core.h>",
           "void* y0vk_resolve(const char* name);", "extern __thread y0_ctx* y0vk_ctx;", ""]
    for n in names:
        ret, params = cmds[n]
        body = []
        args = []
        for i, (ty, base) in enumerate(params):
            star = "*" in ty
            if base == "VkAllocationCallbacks" and star:
                args.append("NULL")
            elif base in floats and not star:
                lane = floats[base]
                src = f"&c->xmm[{i}].{lane}[0]" if i < 4 else f"(void*)(c->rsp + {8 + 8 * i})"
                body.append(f"    {ty} a{i}; memcpy(&a{i}, {src}, sizeof a{i});")
                args.append(f"a{i}")
            elif base in aggregates and not star:
                body.append(f"    {ty} a{i}; uint64_t r{i} = ARG(c, {i}); memcpy(&a{i}, sizeof a{i} > 8 ? (const void*)r{i} : (const void*)&r{i}, sizeof a{i});")
                args.append(f"a{i}")
            else:
                args.append(f"({ty})(uintptr_t)ARG(c, {i})")
        call = f"p({', '.join(args)})"
        out.append(f"__attribute__((weak)) void y0vk_{n}(y0_ctx* c) {{")
        out.append(f"    static PFN_{n} p;")
        out.append(f"    if (!p && !(p = (PFN_{n})y0vk_resolve(\"{n}\"))) y0_fatal(\"vulkan: {n} unavailable\");")
        out += body
        out.append("    y0_ctx* s = y0vk_ctx; y0vk_ctx = c;")
        if ret == "void":
            out.append(f"    {call};")
        elif ret in floats:
            out.append(f"    {ret} r = {call}; memcpy(&c->xmm[0], &r, sizeof r);")
        else:
            out.append(f"    RET(c, (uint64_t)(uintptr_t){call});")
        out.append("    y0vk_ctx = s;")
        out.append("}")
    allnames = names + EXTRA
    for n in EXTRA:
        out.append(f"void y0vk_{n}(y0_ctx* c);")
    out.append("const y0_export y0_vk_exports[] = {")
    out += [f"    {{ \"vulkan-1\", \"{n}\", y0vk_{n} }}," for n in allnames]
    out.append("};")
    out.append("const size_t y0_vk_nexports = sizeof y0_vk_exports / sizeof *y0_vk_exports;")
    open(outpath, "w").write("\n".join(out) + "\n")
    print(f"{len(allnames)} vulkan entry points")


if __name__ == "__main__":
    main(*sys.argv[1:])
