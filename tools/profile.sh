#!/bin/bash
secs=${1:-5}
pid=$(pgrep -n y0game) || { echo "y0game not running"; exit 1; }
out=${2:-/tmp/y0profile.txt}
sample "$pid" "$secs" -file "$out" >/dev/null 2>&1
python3 - "$out" <<'PY'
import re, sys
txt = open(sys.argv[1]).read()
sec = txt[txt.index("Sort by top of stack"):]
idle = re.compile(r"psynch_cvwait|workq_kernreturn|semwait_signal|semaphore_wait|mach_msg2")
rows = []
for l in sec.split("\n")[1:]:
    m = re.match(r"\s+(\S+)\s+\(in ([^)]+)\)\s+(\d+)", l)
    if m and not idle.search(m.group(1)):
        rows.append((int(m.group(3)), m.group(1)))
busy = sum(n for n, _ in rows)
game = sum(n for n, f in rows if f.startswith("f_"))
print(f"busy samples {busy}, recompiled game code {100 * game // max(busy, 1)}%")
for n, f in rows[:30]:
    print(f"{n:6d} {f}")
PY
