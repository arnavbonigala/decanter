import re, sys

def split_args(s):
    out, depth, cur, i, q = [], 0, "", 0, None
    while i < len(s):
        ch = s[i]
        if q:
            cur += ch
            if ch == "\\":
                cur += s[i + 1]
                i += 1
            elif ch == q:
                q = None
        elif ch in "\"'":
            q = ch
            cur += ch
        elif ch in "([{":
            depth += 1
            cur += ch
        elif ch in ")]}":
            depth -= 1
            cur += ch
        elif ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
        else:
            cur += ch
        i += 1
    if cur.strip():
        out.append(cur.strip())
    return out

def find_close(s, start):
    depth, q, i = 0, None, start
    while i < len(s):
        ch = s[i]
        if q:
            if ch == "\\":
                i += 1
            elif ch == q:
                q = None
        elif ch in "\"'":
            q = ch
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise ValueError("unbalanced")

def rewrite(src):
    out, i, n = [], 0, 0
    pat = re.compile(r"(?<![A-Za-z0-9_])L\(")
    while True:
        m = pat.search(src, i)
        if not m:
            out.append(src[i:])
            return "".join(out)
        open_at = m.end() - 1
        close = find_close(src, open_at)
        args = split_args(src[open_at + 1:close])
        semi = close + 1
        if len(args) <= 1 or src[semi:semi + 1] != ";" or src[max(0, m.start() - 7):m.start()].strip().endswith("void"):
            out.append(src[i:close + 1])
            i = close + 1
            continue
        tmps = []
        decl = ""
        for a in args[1:]:
            n += 1
            t = f"_o{n}"
            decl += f"__typeof__(1 ? ({a}) : ({a})) {t} = ({a}); "
            tmps.append(t)
        out.append(src[i:m.start()])
        out.append("{ " + decl + "L(" + ", ".join([args[0]] + tmps) + "); }")
        i = semi + 1

print(rewrite(open(sys.argv[1]).read()), end="")
