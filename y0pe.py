import os
import struct
import pefile

DEFAULT_EXE = os.environ.get("Y0_EXE", os.path.expanduser("~/Games/Yakuza0/Yakuza0.exe"))


class Image:
    def __init__(self, path=DEFAULT_EXE, base=None, name_off=0):
        self.path = path
        self.name_off = name_off
        self.pe = pefile.PE(path, fast_load=True)
        self.pe.parse_data_directories(directories=[
            pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"],
            pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"],
            pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_BASERELOC"],
        ])
        self.preferred = self.pe.OPTIONAL_HEADER.ImageBase
        self.base = base if base is not None else self.preferred
        self.size = self.pe.OPTIONAL_HEADER.SizeOfImage
        self.mem = bytearray(self.size)
        hdr = self.pe.OPTIONAL_HEADER.SizeOfHeaders
        self.mem[:hdr] = self.pe.__data__[:hdr]
        self.sections = []
        for s in self.pe.sections:
            raw = s.get_data()
            n = min(len(raw), s.Misc_VirtualSize or len(raw))
            self.mem[s.VirtualAddress:s.VirtualAddress + n] = raw[:n]
            self.sections.append((s.Name.rstrip(b"\0").decode(), s.VirtualAddress,
                                  max(s.Misc_VirtualSize, s.SizeOfRawData), s.Characteristics))
        ex = [x for x in self.sections if x[3] & 0x20000000] or [next(x for x in self.sections if x[0] == ".text")]
        lo = min(x[1] for x in ex)
        self.text = (".text", lo, max(x[1] + x[2] for x in ex) - lo, ex[0][3])
        delta = self.base - self.preferred
        if delta:
            for blk in getattr(self.pe, "DIRECTORY_ENTRY_BASERELOC", []):
                for e in blk.entries:
                    if e.type == 10:
                        v = struct.unpack_from("<Q", self.mem, e.rva)[0]
                        struct.pack_into("<Q", self.mem, e.rva, (v + delta) & 0xffffffffffffffff)
                    elif e.type == 3:
                        v = struct.unpack_from("<I", self.mem, e.rva)[0]
                        struct.pack_into("<I", self.mem, e.rva, (v + delta) & 0xffffffff)
        self.imports = {}
        for e in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            for i in e.imports:
                name = i.name.decode() if i.name else f"ord_{i.ordinal}"
                self.imports[i.address + delta] = (e.dll.decode(), name)

    def section_of(self, rva):
        for s in self.sections:
            if s[1] <= rva < s[1] + s[2]:
                return s[0]
        return None

    def is_ro(self, rva):
        for s in self.sections:
            if s[1] <= rva < s[1] + s[2]:
                return not (s[3] & 0x80000000)
        return False

    def in_text(self, va):
        rva = va - self.base
        return self.text[1] <= rva < self.text[1] + self.text[2]

    def u32(self, rva):
        return struct.unpack_from("<I", self.mem, rva)[0]

    def code(self, va, n):
        rva = va - self.base
        return bytes(self.mem[rva:rva + n])

    def runtime_functions(self):
        d = self.pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
        out = []
        for off in range(d.VirtualAddress, d.VirtualAddress + d.Size, 12):
            b, e, u = struct.unpack_from("<III", self.mem, off)
            if b:
                out.append((b, e, u))
        return out

    def unwind(self, urva):
        vf, prolog, ncodes, fr = struct.unpack_from("<BBBB", self.mem, urva)
        flags = vf >> 3
        tail = urva + 4 + 2 * ((ncodes + 1) & ~1)
        info = {"flags": flags, "prolog": prolog, "ncodes": ncodes, "frame_reg": fr & 15}
        if flags & 4:
            info["chain"] = struct.unpack_from("<III", self.mem, tail)
        elif flags & 3:
            info["handler"] = self.u32(tail)
            info["hdata"] = tail + 4
        return info

    def functions(self):
        rfs = self.runtime_functions()
        roots = {}
        chunks = []
        for b, e, u in rfs:
            info = self.unwind(u)
            seen = 0
            while "chain" in info and seen < 32:
                cb, ce, cu = info["chain"]
                info = self.unwind(cu)
                seen += 1
                root = cb
            if seen:
                chunks.append((root, b, e))
            else:
                roots[b] = {"start": b, "end": e, "unwind": info, "chunks": []}
        for root, b, e in chunks:
            if root in roots:
                roots[root]["chunks"].append((b, e))
        return [roots[k] for k in sorted(roots)], len(rfs), len(chunks)
