import struct
import sys

import pefile


def streams(data):
    bs, _, nblocks, dirbytes, _, mapaddr = struct.unpack_from("<6I", data, 32)
    nd = (dirbytes + bs - 1) // bs
    dblocks = struct.unpack_from(f"<{nd}I", data, mapaddr * bs)
    d = b"".join(data[b * bs:(b + 1) * bs] for b in dblocks)[:dirbytes]
    n = struct.unpack_from("<I", d, 0)[0]
    sizes = struct.unpack_from(f"<{n}I", d, 4)
    off = 4 + 4 * n
    out = []
    for s in sizes:
        if s == 0xffffffff:
            out.append(b"")
            continue
        k = (s + bs - 1) // bs
        blocks = struct.unpack_from(f"<{k}I", d, off)
        off += 4 * k
        out.append(b"".join(data[b * bs:(b + 1) * bs] for b in blocks)[:s])
    return out


def publics(pdb_path, pe_path):
    st = streams(open(pdb_path, "rb").read())
    sym_idx = struct.unpack_from("<H", st[3], 20)[0]
    secs = pefile.PE(pe_path, fast_load=True).sections
    rec = st[sym_idx]
    i, out = 0, []
    while i + 4 <= len(rec):
        ln, kind = struct.unpack_from("<HH", rec, i)
        if kind == 0x110E:
            _, off, seg = struct.unpack_from("<IIH", rec, i + 4)
            name = rec[i + 14:rec.index(b"\0", i + 14)].decode(errors="replace")
            if 0 < seg <= len(secs):
                out.append((secs[seg - 1].VirtualAddress + off, name))
        i += ln + 2
    return sorted(out)


if __name__ == "__main__":
    for rva, name in publics(sys.argv[1], sys.argv[2]):
        print(f"{rva:08x} {name}")
