import sys

ALLOW = {
    "cpuid": "the recompiler models an AVX2/FMA/BMI2 CPU without AVX-512, so feature bits and brand differ from the reference CPU",
    "alloc": "0x200000000 is inside the macOS dyld shared cache",
    "error": "the Windows reference inherits SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX from sshd",
    "mouse": "the reference PC had no mouse attached; the Mac always has a pointing device",
    "show": "ShowCursor starts at -1 without a mouse; the reference PC had none",
    "only": "D3D11 on Metal reports feature level 11_0, so a request for only 12_0 fails; Windows GPUs with 12_0 support succeed",
    "display": "the reference PC's primary monitor is not display 0",
}
ALLOW_PREFIX = {
    "fmt 6 ": "Metal has no 3-channel 32-bit float texture format, so R32G32B32_FLOAT is vertex/buffer only",
    "r32 uint atomics": "Metal blending has no logic ops, so OUTPUT_MERGER_LOGIC_OP is not reported",
}

def main(ref_path, mac_path):
    ref = open(ref_path, "rb").read().decode("latin1").splitlines()
    mac = open(mac_path, "rb").read().decode("latin1").splitlines()
    name = ref_path.rsplit("/", 1)[-1][:-4]
    bad = 0
    section = ""
    for i in range(max(len(ref), len(mac))):
        r = ref[i] if i < len(ref) else "<missing>"
        m = mac[i] if i < len(mac) else "<missing>"
        if r.startswith("== "):
            section = r[3:]
        if r == m:
            continue
        why = ALLOW.get(r.split(" ")[0]) or next((w for k, w in ALLOW_PREFIX.items() if r.startswith(k)), None)
        if why:
            print(f"  allowed  [{section}] {r!r} vs {m!r} ({why})")
            continue
        bad += 1
        print(f"  DIFF     [{section}] line {i + 1}\n      win {r}\n      mac {m}")
    total = len(ref)
    print(f"{name}: {total - bad}/{total} lines match")
    return bad

sys.exit(1 if main(sys.argv[1], sys.argv[2]) else 0)
