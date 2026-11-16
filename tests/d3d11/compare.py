import sys, os, numpy as np

ALLOW = {
    'bc1': ('bytes', 4, 'BC1 palette interpolation precision is implementation defined'),
    'fmt_r32f': ('f32', 1, 'float32 render target within 1 ulp'),
    'fmt_rgb10a2': ('a2', 1, '2-bit alpha of 0.5 rounds either way; RGB must match'),
    'bc3': ('bytes', 4, 'BC3 color and alpha interpolation precision is implementation defined'),
    'bc5': ('bytes', 6, 'BC5 channel interpolation precision is implementation defined'),
    'depth_d32_values': ('f32', 16, 'interpolated depth precision is implementation defined'),
}

def check(name, a, b, tol):
    rule = ALLOW.get(name)
    if rule and rule[0] == 'f32':
        x, y = a.view(np.int32), b.view(np.int32)
        return int(np.abs(x.astype(np.int64) - y).max()) <= rule[1], 'ulps'
    if rule and rule[0] == 'a2':
        x, y = a.view(np.uint32), b.view(np.uint32)
        rgb = all(((x >> s) & 1023 == (y >> s) & 1023).all() for s in (0, 10, 20))
        return rgb and int(np.abs((x >> 30).astype(int) - (y >> 30)).max()) <= rule[1], 'alpha'
    d = np.abs(a.astype(int) - b)
    return int(d.max()) <= (rule[1] if rule else tol), 'bytes'

ref, mac = sys.argv[1], sys.argv[2]
tol = int(sys.argv[3]) if len(sys.argv) > 3 else 2
bad = 0
for n in sorted(os.listdir(ref)):
    if not n.endswith('.bin'): continue
    name = n[:-4]
    a = np.frombuffer(open(f'{ref}/{n}', 'rb').read(), np.uint8)
    p = f'{mac}/{n}'
    if not os.path.exists(p): print(f'MISSING {name}'); bad += 1; continue
    b = np.frombuffer(open(p, 'rb').read(), np.uint8)
    if a.size != b.size: print(f'SIZE    {name} {a.size} vs {b.size}'); bad += 1; continue
    ok, _ = check(name, a, b, tol)
    d = np.abs(a.astype(int) - b)
    exact = d.max() <= tol
    status = 'PASS' if exact else ('ALLOWED' if ok else 'FAIL')
    bad += not ok
    note = f'  ({ALLOW[name][2]})' if status == 'ALLOWED' else ''
    print(f'{status:8} {name:22} max byte diff {d.max():3}{note}')
print(f'{bad} failing')
sys.exit(1 if bad else 0)
