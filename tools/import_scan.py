import json, mmap, os, struct, sys

def rva_to_off(secs, rva):
    for va, vsz, raw, rsz in secs:
        if va <= rva < va + max(vsz, rsz):
            return rva - va + raw
    return None

def cstr(m, off):
    end = m.find(b"\0", off, off + 512)
    return m[off:end].decode("latin1") if end > off else ""

def pe_imports(path):
    with open(path, "rb") as f:
        try:
            m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
        except ValueError:
            return None
        try:
            if m[:2] != b"MZ":
                return None
            pe = struct.unpack_from("<I", m, 0x3C)[0]
            if m[pe:pe + 4] != b"PE\0\0":
                return None
            machine, nsec = struct.unpack_from("<HH", m, pe + 4)
            optsz = struct.unpack_from("<H", m, pe + 20)[0]
            opt = pe + 24
            magic = struct.unpack_from("<H", m, opt)[0]
            dd = opt + (112 if magic == 0x20B else 96)
            secs = []
            sec_names = []
            for i in range(nsec):
                s = opt + optsz + i * 40
                name = m[s:s + 8].rstrip(b"\0").decode("latin1")
                vsz, va, rsz, raw = struct.unpack_from("<IIII", m, s + 8)
                secs.append((va, vsz, raw, rsz))
                sec_names.append(name)
            ptr = 8 if magic == 0x20B else 4
            out = {}

            def thunks(off, dll):
                fns = out.setdefault(dll.lower(), set())
                while off is not None:
                    v = struct.unpack_from("<Q" if ptr == 8 else "<I", m, off)[0]
                    if not v:
                        break
                    if v >> (63 if ptr == 8 else 31):
                        fns.add("#%d" % (v & 0xFFFF))
                    else:
                        no = rva_to_off(secs, v & 0x7FFFFFFF)
                        if no is not None:
                            fns.add(cstr(m, no + 2))
                    off += ptr

            irva = struct.unpack_from("<I", m, dd + 8)[0]
            off = rva_to_off(secs, irva) if irva else None
            while off is not None:
                ilt, _, _, nrva, iat = struct.unpack_from("<IIIII", m, off)
                if not nrva:
                    break
                no = rva_to_off(secs, nrva)
                if no is None:
                    break
                thunks(rva_to_off(secs, ilt or iat), cstr(m, no))
                off += 20
            drva = struct.unpack_from("<I", m, dd + 13 * 8)[0]
            off = rva_to_off(secs, drva) if drva else None
            while off is not None:
                attr, nrva, _, _, intrva = struct.unpack_from("<IIIII", m, off)
                if not nrva:
                    break
                no = rva_to_off(secs, nrva)
                if no is None:
                    break
                thunks(rva_to_off(secs, intrva), cstr(m, no))
                off += 32
            return {"machine": machine, "sections": sec_names, "imports": {k: sorted(v) for k, v in out.items()}}
        except (struct.error, IndexError):
            return None
        finally:
            m.close()

def scan(root):
    files = {}
    for d, dirs, fs in os.walk(root):
        for fn in fs:
            if fn.lower().endswith((".exe", ".dll", ".asi")):
                p = os.path.join(d, fn)
                try:
                    if os.path.getsize(p) > 1 << 31:
                        continue
                    r = pe_imports(p)
                except OSError:
                    continue
                if r:
                    files[os.path.relpath(p, root)] = r
    return files

if __name__ == "__main__":
    res = {}
    for root in sys.argv[2:]:
        res[root] = scan(root)
        print(root, len(res[root]), file=sys.stderr)
    with open(sys.argv[1], "w") as f:
        json.dump(res, f)
