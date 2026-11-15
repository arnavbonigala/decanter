import csv
import glob
import re
import sys

sys.path.insert(0, ".")
from y0pe import Image
from liftfn import FnLifter


def main(pattern):
    img = Image()
    fl = FnLifter(img)
    fl.abi_flags = True
    fl.abi_calls = True
    funcs, _, _ = img.functions()
    by_rva = {f["start"]: f for f in funcs}
    known = set(int(r[0], 16) for r in csv.reader(open("out/functions_table.csv")) if r and r[0].startswith("0x"))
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
            r = int(m.group(1), 16)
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
