import sys

ALLOW = {
    "cpuid": "the recompiler models an SSE4.1 CPU; SSE4.2 and AVX are not advertised",
    "alloc": "0x200000000 is inside the macOS dyld shared cache",
    "error": "the Windows reference inherits SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX from sshd",
    "mouse": "the reference PC had no mouse attached; the Mac always has a pointing device",
    "show": "ShowCursor starts at -1 without a mouse; the reference PC had none",
    "display": "the reference PC's primary monitor is not display 0",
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
        why = ALLOW.get(r.split(" ")[0])
        if why:
            print(f"  allowed  [{section}] {r!r} vs {m!r} ({why})")
            continue
        bad += 1
        print(f"  DIFF     [{section}] line {i + 1}\n      win {r}\n      mac {m}")
    total = len(ref)
    print(f"{name}: {total - bad}/{total} lines match")
    return bad

sys.exit(1 if main(sys.argv[1], sys.argv[2]) else 0)
