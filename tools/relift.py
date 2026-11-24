import csv
import glob
import json
import os
import re
import sys

sys.path.insert(0, ".")
from y0pe import Image
from liftfn import FnLifter


def main(pattern):
    mods = [{"path": None, "base": None, "name_off": 0}]
    if os.path.exists("out/modules.json"):
        mods = json.load(open("out/modules.json"))
    known_all = set(int(r[0], 16) for r in csv.reader(open("out/functions_table.csv")) if r and r[0].startswith("0x"))
    ctx = []
    for i, m in enumerate(mods):
        img = (Image(base=m["base"]) if m.get("base") else Image()) if i == 0 else Image(m["path"], base=m["base"], name_off=m["name_off"])
        fl = FnLifter(img)
        fl.abi_flags = True
        fl.abi_calls = True
        funcs, _, _ = img.functions()
        lo = m["name_off"]
        hi = mods[i + 1]["name_off"] if i + 1 < len(mods) else 1 << 62
        ctx.append((lo, hi, fl, {f["start"]: f for f in funcs}, set(r - lo for r in known_all if lo <= r < hi)))
    head = re.compile(r"^void f_([0-9a-f]+)\(y0_ctx\* ?c\) ?\{", re.M)
    for path in sorted(glob.glob("out/lifted/shard_*.c")):
        src = open(path).read()
        heads = list(head.finditer(src))
        out, pos, n = [], 0, 0
        for k, m in enumerate(heads):
            end = heads[k + 1].start() if k + 1 < len(heads) else len(src)
            body = src[m.start():end]
            if not re.search(pattern, body):
                continue
            g = int(m.group(1), 16)
            lo, hi, fl, by_rva, known = next(x for x in ctx if x[0] <= g < x[1])
            r = g - lo
            res = fl.lift_function(by_rva[r], known_starts=known) if r in by_rva else fl.lift_synthetic(r, known)
            out.append(src[pos:m.start()])
            out.append(res[0] + "\n")
            pos = end
            n += 1
        if n:
            out.append(src[pos:])
            open(path, "w").write("".join(out))
            print(f"{path}: relifted {n}")


if __name__ == "__main__":
    main(sys.argv[1])
