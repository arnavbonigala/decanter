import re, sys, collections
lines = open("/tmp/y0profile.txt").read().split("\n")
si = [i for i, l in enumerate(lines) if "main-thread" in l][0]
end = si + 1
while end < len(lines) and not re.match(r"^    \d+ Thread_", lines[end]):
    end += 1
incl, stack = collections.Counter(), []
for l in lines[si + 1:end]:
    m = re.match(r"^([ +!:|]*)(\d+) (\S+)", l)
    if not m:
        continue
    d, n, f = len(m.group(1)), int(m.group(2)), m.group(3)
    while stack and stack[-1][0] >= d:
        stack.pop()
    if f not in [s[1] for s in stack]:
        incl[f] += n
    stack.append((d, f))
tot = int(re.match(r"^    (\d+)", lines[si]).group(1))
for f in sys.argv[1:]:
    print(f"{100 * incl[f] / tot:5.1f}% {f}")
