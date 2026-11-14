import re
import subprocess
import sys

out = subprocess.run(["atos", "-o", "out/build/y0game"] + sys.argv[1:], capture_output=True, text=True).stdout
for line in out.splitlines():
    m = re.search(r"\((shard_\d+\.c):(\d+)\)", line)
    if not m:
        print(line)
        continue
    src = open("out/lifted/" + m.group(1)).read().splitlines()
    n = int(m.group(2)) - 1
    lab = next((re.search(r"L_([0-9a-f]+):", src[k]).group(1) for k in range(n, -1, -1) if re.search(r"L_([0-9a-f]+):", src[k])), "?")
    fn = next((src[k].split("(")[0] for k in range(n, -1, -1) if src[k].startswith("void f_")), "?")
    print(f"{line}\n  in {fn}, after label 0x{lab}: {src[n][:160]}")
