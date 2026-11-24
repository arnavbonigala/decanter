import os, re, sys

LIMIT = int(os.environ.get("Y0_SHARD_BYTES", 3 << 20))


def split(path, start):
    src = open(path).read()
    head_end = src.index("\nvoid f_") + 1
    head, body = src[:head_end], src[head_end:]
    if len(body) <= LIMIT:
        return start, []
    cuts = [m.start() + 1 for m in re.finditer(r"\nvoid f_", body)]
    parts, lo = [], 0
    for c in cuts:
        if c - lo >= LIMIT:
            parts.append(body[lo:c])
            lo = c
    parts.append(body[lo:])
    with open(path, "w") as f:
        f.write(head + parts[0])
    made = []
    for p in parts[1:]:
        out = os.path.join(os.path.dirname(path), f"shard_{start:03d}.c")
        with open(out, "w") as f:
            f.write(head + p)
        made.append(out)
        start += 1
    return start, made


def main(d):
    shards = sorted(f for f in os.listdir(d) if re.fullmatch(r"shard_\d+\.c", f))
    nxt = max(int(f[6:-2]) for f in shards) + 1
    for f in shards:
        nxt, made = split(os.path.join(d, f), nxt)
        for m in made:
            print(m)


if __name__ == "__main__":
    main(sys.argv[1])
