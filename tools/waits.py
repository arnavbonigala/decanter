import re, sys, collections
lines = open(sys.argv[1] if len(sys.argv) > 1 else "/tmp/y0profile.txt").read().split("\n")
si = [i for i, l in enumerate(lines) if "main-thread" in l][0]
end = si + 1
while end < len(lines) and not re.match(r"^    \d+ Thread_", lines[end]):
    end += 1
stack, acc, tot = [], collections.Counter(), int(re.match(r"^    (\d+)", lines[si]).group(1))
idle = re.compile(r"psynch_cvwait|semaphore_wait|semwait_signal|mach_msg2|semaphore_timedwait")
for l in lines[si + 1:end]:
    m = re.match(r"^([ +!:|]*)(\d+) (\S+)", l)
    if not m:
        continue
    d, n, f = len(m.group(1)), int(m.group(2)), m.group(3)
    while stack and stack[-1][0] >= d:
        stack.pop()
    stack.append((d, f))
    if idle.search(f):
        chain = [s[1] for s in stack if s[1].startswith(("f_", "h_", "ctx_", "swap_", "-[", "y0_"))][-3:]
        acc[" > ".join(chain)] += n
print(f"main thread samples {tot}, waiting {sum(acc.values())}")
for k, v in acc.most_common(6):
    print(v, k)
