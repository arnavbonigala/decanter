import os
import struct
import subprocess
import sys
import tempfile

import pefile


def best_icon(pe):
    groups, icons = [], {}
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        for e in t.directory.entries:
            for l in e.directory.entries:
                d = l.data.struct
                blob = pe.get_memory_mapped_image()[d.OffsetToData:d.OffsetToData + d.Size]
                if t.id == 14:
                    groups.append(blob)
                elif t.id == 3:
                    icons[e.id] = blob
    best = None
    for g in groups:
        n = struct.unpack_from("<H", g, 4)[0]
        for k in range(n):
            w, h, _, _, _, bpp, size, rid = struct.unpack_from("<BBBBHHIH", g, 6 + 14 * k)
            w = w or 256
            if rid in icons and (best is None or (w, bpp) > best[:2]):
                best = (w, bpp, h or 256, icons[rid])
    return best


def main(exe, out):
    pe = pefile.PE(exe, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_RESOURCE"]])
    w, bpp, h, data = best_icon(pe)
    tmp = tempfile.mkdtemp()
    ico = os.path.join(tmp, "i.ico")
    with open(ico, "wb") as f:
        f.write(struct.pack("<HHH", 0, 1, 1))
        f.write(struct.pack("<BBBBHHII", w % 256, h % 256, 0, 0, 1, bpp, len(data), 22))
        f.write(data)
    png = os.path.join(tmp, "i.png")
    subprocess.run(["sips", "-s", "format", "png", ico, "--out", png], check=True, capture_output=True)
    iset = os.path.join(tmp, "i.iconset")
    os.mkdir(iset)
    for s in (16, 32, 64, 128, 256, 512):
        for scale, suf in ((1, ""), (2, "@2x")):
            subprocess.run(["sips", "-z", str(s * scale), str(s * scale), png, "--out", os.path.join(iset, f"icon_{s}x{s}{suf}.png")], check=True, capture_output=True)
    subprocess.run(["iconutil", "-c", "icns", iset, "-o", out], check=True)
    print(out, f"from {w}px icon")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
