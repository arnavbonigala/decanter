import glob
import re
import sys

names = set(sys.argv[1:])
undo = "--undo" in names
names.discard("--undo")
for path in glob.glob("out/lifted/shard_*.c"):
    src = open(path).read()
    if undo:
        new = re.sub(r'fprintf\(stderr,"\[probe\][^;]*;', "", src)
    else:
        new = re.sub(r"^(void (f_[0-9a-f]+)\(y0_ctx\* ?c\) ?\{)", lambda m: m.group(1) + (f'fprintf(stderr,"[probe] {m.group(2)} rcx=%llx rdx=%llx\\n",(unsigned long long)c->rcx,(unsigned long long)c->rdx);' if m.group(2) in names else ""), src, flags=re.M)
    if new != src:
        if "<stdio.h>" not in new:
            new = "#include <stdio.h>\n" + new
        open(path, "w").write(new)
        print(path)
