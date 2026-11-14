import re, sys

for path in sys.argv[1:]:
    src = open(path).read()
    out, pos = [], 0
    for m in re.finditer(r"^void (f_[0-9a-f]+)\(y0_ctx\* ?c\)\s*\{", src, re.M):
        out.append(src[pos:m.start()])
        pos = m.start()
    out.append(src[pos:])
    fixed = 0
    chunks = []
    for ch in out:
        defined = set(re.findall(r"^\s*(L_[0-9a-f]+):", ch, re.M)) | set(re.findall(r"[;{}]\s*(L_[0-9a-f]+):", ch))
        def repl(m):
            nonlocal fixed
            lab = m.group(1)
            if lab in defined:
                return m.group(0)
            fixed += 1
            return '{y0_trap(c,0x%sull,"jump to undecoded address");return;}' % lab[2:]
        chunks.append(re.sub(r"goto (L_[0-9a-f]+);", repl, ch))
    if fixed:
        open(path, "w").write("".join(chunks))
        print(f"{path}: {fixed} undefined-label jumps replaced with traps")
