import re, sys, collections
lines = open(sys.argv[1] if len(sys.argv) > 1 else "/tmp/y0profile.txt").read().split("\n")
idle = re.compile(r"psynch_cvwait|workq_kernreturn|semwait_signal|semaphore_wait|mach_msg2|__psynch")
starts = [i for i, l in enumerate(lines) if re.match(r"^    \d+ Thread_", l)]
for si in starts:
    end = si + 1
    while end < len(lines) and not re.match(r"^    \d+ Thread_", lines[end]) and lines[end].strip():
        end += 1
    rows = []
    for l in lines[si + 1:end]:
        m = re.match(r"^([ +!:|]*)(\d+) (\S+)", l)
        if m:
            rows.append((len(m.group(1)), int(m.group(2)), m.group(3)))
    selfc = collections.Counter()
    for k, (d, n, f) in enumerate(rows):
        kids, j, md = 0, k + 1, None
        while j < len(rows) and rows[j][0] > d:
            md = rows[j][0] if md is None else md
            if rows[j][0] == md:
                kids += rows[j][1]
            j += 1
        selfc[f] += n - kids
    tot = int(re.match(r"^    (\d+)", lines[si]).group(1))
    busy = sum(n for f, n in selfc.items() if not idle.search(f))
    if busy * 5 < tot:
        continue
    print(lines[si].strip()[:70], f"busy {busy}/{tot}")
    for f, n in [x for x in selfc.most_common(40) if not idle.search(x[0])][:10]:
        print("   ", n, f)
