import sys, os, numpy as np
ref, mac = sys.argv[1], sys.argv[2]
tol = int(sys.argv[3]) if len(sys.argv) > 3 else 2
bad = 0
for n in sorted(os.listdir(ref)):
    if not n.endswith('.bin'): continue
    a = np.frombuffer(open(f'{ref}/{n}', 'rb').read(), np.uint8).astype(int)
    p = f'{mac}/{n}'
    if not os.path.exists(p): print(f'MISSING {n[:-4]}'); bad += 1; continue
    b = np.frombuffer(open(p, 'rb').read(), np.uint8).astype(int)
    if a.size != b.size: print(f'SIZE    {n[:-4]} {a.size} vs {b.size}'); bad += 1; continue
    d = np.abs(a - b)
    off = (d > tol).sum()
    status = 'PASS' if off == 0 else 'FAIL'
    bad += off != 0
    print(f'{status:7} {n[:-4]:16} max diff {d.max():3}  bytes off {off}/{a.size}')
print(f'{bad} failing')
sys.exit(1 if bad else 0)
