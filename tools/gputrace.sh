#!/bin/bash
cd "$(dirname "$0")/.."
out=${1:-/tmp/y0gt}
rm -rf "$out.trace"
(Y0_LABELS=1 Y0_NO_DISCORD=1 tools/bench.sh "${ROUTE:-games/yakuza0/booth.route}" 25 > /dev/null 2>&1 &)
sleep 3
until [ "$(grep -c 'passes 7[0-9]' /tmp/y0bench.log 2>/dev/null)" -ge 3 ]; do sleep 2; done
xcrun xctrace record --template 'Metal System Trace' --attach "$(pgrep -x y0game)" --time-limit 3s --output "$out.trace" > /dev/null 2>&1
xcrun xctrace export --input "$out.trace" --xpath '/trace-toc/run[@number="1"]/data/table[@schema="metal-gpu-intervals"]' > "$out.xml" 2>/dev/null
python3 - "$out.xml" <<'PY'
import re, sys, collections
t = open(sys.argv[1]).read()
idv = {}
frag = collections.Counter(); vert = collections.Counter()
for row in re.findall(r'<row>(.*?)</row>', t, re.S):
    vals = []
    for tag, i, f, v, r in re.findall(r'<([a-z\-]+) (?:id="(\d+)" fmt="([^"]*)"(?: [^>]*)?>([^<]*)|ref="(\d+)")', row):
        if i: idv[i] = (f, v); vals.append((f, v))
        else: vals.append(idv.get(r, ('', '')))
    lab = [v[0] for v in vals if re.search(r'ps\d+ \d+x\d+', v[0])]
    if not lab or not vals[1][1].isdigit(): continue
    m = re.search(r'(ps\d+ \d+x\d+ rt\d ds\d draws\d+ cw\d)', lab[0])
    if not m: continue
    key = m.group(1)
    (frag if vals[2][0] == 'Fragment' else vert)[key] += int(vals[1][1])
fr = [int(x) for x in re.findall(r'Frame (\d+)', t)]
n = max(fr) - min(fr) + 1
tot = sum(frag.values())
print(f"frames {n} frag/frame {tot / n / 1e6:.2f} vert/frame {sum(vert.values()) / n / 1e6:.2f}")
for k, v in frag.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 12):
    print(f"{v / n / 1e6:6.3f} ms {100 * v / tot:5.1f}%  vert {vert[k] / n / 1e6:6.3f}  {k}")
PY
pkill -9 -x y0game 2>/dev/null
