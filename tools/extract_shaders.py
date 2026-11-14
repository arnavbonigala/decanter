import glob, os, struct, sys

KIND = {0: "PS", 1: "VS", 2: "GS", 3: "HS", 4: "DS", 5: "CS"}


def shader_version(blob):
    chunks = struct.unpack_from("<I", blob, 28)[0]
    for k in range(min(chunks, 32)):
        off = struct.unpack_from("<I", blob, 32 + 4 * k)[0]
        if blob[off:off + 4] in (b"SHDR", b"SHEX"):
            tok = struct.unpack_from("<I", blob, off + 8)[0]
            return (tok >> 16) & 0xFFFF, (tok >> 4) & 15, tok & 15
    return None


def extract(path, outdir):
    d = open(path, "rb").read()
    found, i = 0, d.find(b"DXBC")
    while i >= 0:
        ver = None
        try:
            size = struct.unpack_from("<I", d, i + 24)[0]
            if 32 < size < 4_000_000 and i + size <= len(d):
                ver = shader_version(d[i:i + size])
        except struct.error:
            pass
        if ver:
            name = f"{os.path.basename(path).rsplit('.', 1)[0]}_{found:04d}.dxbc"
            open(os.path.join(outdir, name), "wb").write(d[i:i + size])
            found += 1
            i = d.find(b"DXBC", i + size)
        else:
            i = d.find(b"DXBC", i + 4)
    return found


if __name__ == "__main__":
    game, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    total = 0
    for p in sorted(glob.glob(os.path.join(game, "data", "shader", "*.par"))):
        n = extract(p, outdir)
        print(os.path.basename(p), n)
        total += n
    print("total", total)
