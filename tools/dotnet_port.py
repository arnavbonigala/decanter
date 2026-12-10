import json, os, shutil, struct, subprocess, sys, tempfile, urllib.request, zipfile
from pathlib import Path

HOME = Path(os.environ.get("Y0_DOTNET_HOME", Path.home() / ".local/share/y0/dotnet-port"))
STEAM_API = Path.home() / "Library/Application Support/Steam/Steam.AppBundle/Steam/Contents/MacOS/Frameworks/Steam Helper.app/Contents/MacOS/libsteam_api.dylib"
BREW_FORMULA = "https://formulae.brew.sh/api/formula/{}.json"
FNALIBS = "https://nightly.link/FNA-XNA/fnalibs-dailies/workflows/ci/main/fnalibs-apple.zip"
DOTNET_INSTALL = "https://dot.net/v1/dotnet-install.sh"

MAC_LIBS = {
    "sdl3": "libSDL3.0.dylib",
    "sdl2": "libSDL2-2.0.0.dylib",
    "fna3d": "libFNA3D.0.dylib",
    "faudio": "libFAudio.0.dylib",
    "libtheorafile": "libtheorafile.dylib",
    "soft_oal": "libopenal.1.dylib",
    "openal32": "libopenal.1.dylib",
    "openal": "libopenal.1.dylib",
    "libopenal": "libopenal.1.dylib",
    "steam_api": "libsteam_api.dylib",
    "steam_api64": "libsteam_api.dylib",
}
WINDOWS_ONLY = {"user32", "kernel32", "gdi32", "advapi32", "shell32", "ole32", "oleaut32", "winmm", "dwmapi", "ntdll",
                "xinput1_3", "xinput1_4", "xinput9_1_0", "dinput8", "d3d9", "d3d11", "d3dcompiler_47", "dxgi", "opengl32",
                "comdlg32", "shcore", "imm32", "psapi", "version", "uxtheme", "winhttp", "ws2_32", "iphlpapi",
                "setupapi", "hid", "dbghelp", "msvcrt", "kernelbase", "wininet", "crypt32", "secur32", "comctl32"}
WINDOWS_PREFIXES = ("d3d", "d2d", "dx", "dwrite", "mf", "x3daudio", "xapofx", "xaudio", "xinput", "dinput")
POSIX = {"libc", "libdl", "libdl.so.2", "libsystem", "/usr/lib/libsystem.dylib", "libobjc", "/usr/lib/libobjc.dylib",
         "libpthread", "libm", "__internal", "libsystem.native", "libmonoposixhelper", "msvcrt"}
FRAMEWORK_PREFIXES = ("System.", "Microsoft.CSharp", "Microsoft.VisualBasic", "Microsoft.Win32", "Microsoft.Extensions",
                      "mscorlib", "netstandard", "WindowsBase", "Mono.")


def norm(lib):
    lib = lib.lower()
    return lib[:-4] if lib.endswith(".dll") else lib


def rva_off(secs, rva):
    for va, vsz, raw, rsz in secs:
        if va <= rva < va + max(vsz, rsz):
            return rva - va + raw
    return None


CODED = {
    "TypeDefOrRef": (2, [2, 1, 0x1B]), "HasConstant": (2, [4, 8, 0x17]),
    "HasCustomAttribute": (5, [6, 4, 1, 2, 8, 9, 0xA, 0, 0xE, 0x17, 0x14, 0x11, 0x1A, 0x1B, 0x20, 0x23, 0x26, 0x27, 0x28, 0x2A, 0x2C, 0x2B]),
    "HasFieldMarshal": (1, [4, 8]), "HasDeclSecurity": (2, [2, 6, 0x20]), "MemberRefParent": (3, [2, 1, 0x1A, 6, 0x1B]),
    "HasSemantics": (1, [0x14, 0x17]), "MethodDefOrRef": (1, [6, 0xA]), "MemberForwarded": (1, [4, 6]),
    "Implementation": (2, [0x26, 0x23, 0x27]), "CustomAttributeType": (3, [6, 0xA]), "ResolutionScope": (2, [0, 0x1A, 0x23, 1]),
}
SCHEMA = [
    "2 S G G G", "cResolutionScope S S", "4 S S cTypeDefOrRef t4 t6", "t4", "2 S B", "t6", "4 2 2 S B t8", "t8", "2 2 S",
    "t2 cTypeDefOrRef", "cMemberRefParent S B", "2 cHasConstant B", "cHasCustomAttribute cCustomAttributeType B",
    "cHasFieldMarshal B", "2 cHasDeclSecurity B", "2 4 t2", "4 t4", "B", "t2 t14", "t14", "2 S cTypeDefOrRef", "t2 t17",
    "t17", "2 S B", "2 t6 cHasSemantics", "t2 cMethodDefOrRef cMethodDefOrRef", "S", "B", "2 cMemberForwarded S t1A",
    "4 t4", "4 4", "4", "4 2 2 2 2 4 B S S", "4", "4 4 4", "2 2 2 2 4 B S S B",
]


def cli_info(path):
    try:
        m = Path(path).read_bytes()
    except OSError:
        return None
    if m[:2] != b"MZ" or len(m) < 0x40:
        return None
    pe = struct.unpack_from("<I", m, 0x3C)[0]
    if m[pe:pe + 4] != b"PE\0\0":
        return None
    machine, nsec = struct.unpack_from("<HH", m, pe + 4)
    optsz = struct.unpack_from("<H", m, pe + 20)[0]
    opt = pe + 24
    magic, = struct.unpack_from("<H", m, opt)
    subsystem, = struct.unpack_from("<H", m, opt + 68)
    dd = opt + (112 if magic == 0x20B else 96)
    secs = []
    for sh_ in range(opt + optsz, opt + optsz + 40 * nsec, 40):
        vsz, va, rsz, raw = struct.unpack_from("<IIII", m, sh_ + 8)
        secs.append((va, vsz, raw, rsz))
    clirva, clisz = struct.unpack_from("<II", m, dd + 14 * 8)
    info = {"machine": {0x14C: "x86", 0x8664: "x64", 0xAA64: "arm64"}.get(machine, hex(machine)),
            "gui": subsystem == 2, "managed": bool(clirva)}
    if not clirva:
        return info
    c = rva_off(secs, clirva)
    mdrva, mdsz, flags, entry = struct.unpack_from("<IIII", m, c + 8)
    info.update(ilonly=bool(flags & 1), x86_only=bool(flags & 2), entry=bool(entry))
    md = rva_off(secs, mdrva)
    vlen, = struct.unpack_from("<I", m, md + 12)
    info["clr"] = m[md + 16:md + 16 + vlen].rstrip(b"\0").decode("latin1")
    p = md + 16 + vlen + 2
    nstreams, = struct.unpack_from("<H", m, p)
    p += 2
    streams = {}
    for _ in range(nstreams):
        off, size = struct.unpack_from("<II", m, p)
        name = m[p + 8:m.index(b"\0", p + 8)].decode()
        streams[name] = md + off
        p += 8 + (len(name) + 4 & ~3)
    t = streams.get("#~", streams.get("#-"))
    strings = streams["#Strings"]
    heaps = m[t + 6]
    valid, = struct.unpack_from("<Q", m, t + 8)
    p = t + 24
    rows = [0] * 64
    for i in range(64):
        if valid >> i & 1:
            rows[i], = struct.unpack_from("<I", m, p)
            p += 4
    if heaps & 0x40:
        p += 4
    sizes = {"S": 4 if heaps & 1 else 2, "G": 4 if heaps & 2 else 2, "B": 4 if heaps & 4 else 2, "2": 2, "4": 4}

    def colsize(col):
        if col in sizes:
            return sizes[col]
        if col[0] == "t":
            return 2 if rows[int(col[1:], 16)] < 0x10000 else 4
        bits, tabs = CODED[col[1:]]
        return 2 if max(rows[x] for x in tabs) < 1 << (16 - bits) else 4

    layout = []
    for spec in SCHEMA:
        layout.append([(col, colsize(col)) for col in spec.split()])
    tables = {}
    for i, cols in enumerate(layout):
        tables[i] = (p, cols, sum(s for _, s in cols))
        p += rows[i] * tables[i][2]

    def read(tab):
        base, cols, rsz = tables[tab]
        for r in range(rows[tab]):
            o, out = base + r * rsz, []
            for _, s in cols:
                out.append(struct.unpack_from("<H" if s == 2 else "<I", m, o)[0])
                o += s
            yield out

    def s(idx):
        return m[strings + idx:m.index(b"\0", strings + idx)].decode("utf-8", "replace")

    modrefs = [s(r[0]) for r in read(0x1A)]
    pinv = {}
    for r in read(0x1C):
        if 0 < r[3] <= len(modrefs):
            pinv.setdefault(modrefs[r[3] - 1], set()).add(s(r[2]))
    asm = next(read(0x20), None)
    info["name"] = s(asm[7]) if asm else Path(path).stem
    info["version"] = ".".join(map(str, asm[1:5])) if asm else None
    info["refs"] = {s(r[6]): "%d.%d.%d.%d" % tuple(r[:4]) for r in read(0x23)}
    info["pinvoke"] = {k: sorted(v) for k, v in pinv.items()}
    return info


def scan(game):
    files = {}
    for root, dirs, names in os.walk(game):
        dirs[:] = [d for d in dirs if d.lower() not in ("content", "__macosx")]
        for n in names:
            if n.lower().endswith((".dll", ".exe")):
                rel = os.path.relpath(os.path.join(root, n), game)
                info = cli_info(os.path.join(root, n))
                if info:
                    files[rel] = info
    return files


def is_framework(name):
    return name.startswith(FRAMEWORK_PREFIXES) and not name.startswith("Microsoft.Xna")


def find_entry(game, files):
    configs = sorted(Path(game).glob("*.runtimeconfig.json"))
    for rc in configs:
        dll = rc.name[:-len(".runtimeconfig.json")] + ".dll"
        if dll in files and files[dll]["managed"]:
            return dll, rc
    exes = [f for f, i in files.items() if os.sep not in f and f.lower().endswith(".exe") and i["managed"]
            and i.get("entry") and not f.lower().endswith(".vshost.exe")]
    exes.sort(key=lambda f: (not files[f]["gui"], -os.path.getsize(os.path.join(game, f))))
    return (exes[0] if exes else None), None


def runtime_pack_files(rc):
    deps = rc.with_name(rc.name.replace(".runtimeconfig.json", ".deps.json"))
    if not deps.exists():
        return set()
    d = json.loads(deps.read_text())
    out = set()
    for target in d.get("targets", {}).values():
        for lib, v in target.items():
            if lib.startswith("runtimepack.") or lib.startswith("runtime.win"):
                for kind in ("runtime", "native"):
                    out.update(Path(k).name for k in v.get(kind, {}))
    return out


def detect(game):
    game = os.path.abspath(game)
    files = scan(game)
    managed = {f: i for f, i in files.items() if i["managed"]}
    native = sorted(f for f, i in files.items() if not i["managed"])
    entry, rc = find_entry(game, files)
    blockers, notes = [], []
    res = {"game_dir": game, "dotnet": bool(managed), "entry": entry}
    if not managed:
        res["blockers"] = ["no managed assemblies: not a .NET game"]
        return res
    if not entry:
        blockers.append("no managed entry executable found")
    skip = set()
    if rc:
        cfg = json.loads(rc.read_text())["runtimeOptions"]
        fws = cfg.get("frameworks") or ([cfg["framework"]] if "framework" in cfg else []) or cfg.get("includedFrameworks", [])
        core = next((f for f in fws if f["name"] == "Microsoft.NETCore.App"), None)
        res["runtime"] = {"kind": "netcore", "tfm": cfg.get("tfm"), "version": core and core["version"],
                          "self_contained": "includedFrameworks" in cfg, "frameworks": [f["name"] for f in fws]}
        for f in fws:
            if f["name"] != "Microsoft.NETCore.App":
                blockers.append(f"needs {f['name']}, which has no macOS build")
        skip = runtime_pack_files(rc) if res["runtime"]["self_contained"] else set()
    else:
        clr = managed[entry]["clr"] if entry else "v4.0.30319"
        res["runtime"] = {"kind": "netfx", "clr": clr}
        if clr.startswith("v2"):
            notes.append("CLR 2.0 (.NET 2.0-3.5) assembly; runs on Mono's 4.x profile")
    names = {i["name"]: f for f, i in managed.items()}
    refs = {}
    for f, i in managed.items():
        refs.update(i["refs"])
    if "FNA" in names:
        fw = "FNA"
    elif "MonoGame.Framework" in names:
        mg = managed[names["MonoGame.Framework"]]
        dx = any(r.startswith("SharpDX") for r in mg["refs"])
        fw = "MonoGame WindowsDX" if dx else "MonoGame DesktopGL"
        if dx:
            blockers.append("MonoGame WindowsDX renders through Direct3D (SharpDX); needs a DesktopGL build of the game")
    elif any(r.startswith("Microsoft.Xna.Framework") for r in refs):
        fw = "XNA"
        if any(v.startswith("3.") for r, v in refs.items() if r.startswith("Microsoft.Xna")):
            blockers.append("XNA 3.x; FNA implements XNA 4.0 only")
    else:
        fw = "other"
    res["framework"] = fw
    replaced = {"FNA"} if fw in ("FNA", "XNA") and res["runtime"]["kind"] == "netfx" else set()
    pinv = {}
    for f, i in managed.items():
        if Path(f).name in skip or is_framework(i["name"]) or i["name"] in replaced:
            continue
        for lib, fns in i["pinvoke"].items():
            pinv.setdefault(lib, [set(), set()])[0].update(fns)
            pinv[lib][1].add(f)
        if not i.get("ilonly", True):
            blockers.append(f"{f} is a mixed-mode (C++/CLI) assembly with native x86 code")
    if fw in ("FNA", "XNA") and res["runtime"]["kind"] == "netfx":
        for lib in ("SDL3", "SDL2", "FNA3D", "FAudio", "libtheorafile"):
            pinv.setdefault(lib, [set(), {"FNA.dll"}])
    libs = {}
    for lib, (fns, users) in sorted(pinv.items(), key=lambda kv: kv[0].lower()):
        n = norm(lib)
        if n in POSIX or n.startswith("/usr/lib/") or n.startswith("/system/"):
            libs[lib] = {"mac": "system", "functions": len(fns), "from": sorted(users)}
            continue
        if n in MAC_LIBS:
            target = MAC_LIBS[n]
            if target == "libsteam_api.dylib" and not STEAM_API.exists():
                blockers.append("Steamworks needs the Steam client installed")
            libs[lib] = {"mac": target, "functions": len(fns), "from": sorted(users)}
        elif n in WINDOWS_ONLY or n.startswith(WINDOWS_PREFIXES):
            libs[lib] = {"mac": None, "windows_only": True, "functions": sorted(fns), "from": sorted(users)}
            notes.append(f"{', '.join(sorted(users))} P/Invokes Windows-only {lib}: {', '.join(sorted(fns)[:6])}{' ...' if len(fns) > 6 else ''}")
        elif n == "csteamworks":
            libs[lib] = {"mac": None, "functions": len(fns), "from": sorted(users)}
            blockers.append("CSteamworks (Steamworks.NET before 10) has no Mac library here")
        else:
            libs[lib] = {"mac": None, "functions": len(fns), "from": sorted(users)}
            blockers.append(f"no Mac build of native library {lib}")
    res["pinvoke"] = libs
    res["native_dlls"] = [n for n in native if Path(n).name not in skip]
    if "System.Windows.Forms" in refs:
        notes.append("references System.Windows.Forms; only works if it is not used at run time")
    if "System.Drawing" in refs:
        notes.append("references System.Drawing; Mono's needs libgdiplus, which is not bundled")
    if replaced:
        notes.append("FNA.dll is replaced with a current FNA build" if fw == "FNA" else "XNA assemblies are replaced with FNA and its XNA4 ABI shims")
    res["blockers"] = blockers
    res["notes"] = notes
    return res


def sh(*cmd, **kw):
    subprocess.run(cmd, check=True, **kw)


def fetch(url, dest, headers=None):
    req = urllib.request.Request(url, headers={"User-Agent": "decanter", **(headers or {})})
    with urllib.request.urlopen(req) as r, open(dest, "wb") as f:
        shutil.copyfileobj(r, f)


def brew_bottle(formula, tmp):
    meta = json.load(urllib.request.urlopen(BREW_FORMULA.format(formula)))
    files = meta["bottle"]["stable"]["files"]
    ver = meta["versions"]["stable"]
    tgz = tmp / f"{formula}.tgz"
    fetch((files.get("arm64_tahoe") or files["arm64_sequoia"])["url"], tgz, {"Authorization": "Bearer QQ=="})
    sh("tar", "-xzf", tgz, "-C", tmp)
    tgz.unlink()
    return next((tmp / formula).iterdir()), ver


def ensure_mono():
    root = HOME / "mono"
    if (root / ".done").exists():
        return root
    with tempfile.TemporaryDirectory(dir=HOME) as tmp:
        print("downloading Mono (arm64)", file=sys.stderr)
        src, ver = brew_bottle("mono", Path(tmp))
        shutil.rmtree(root, ignore_errors=True)
        root.mkdir(parents=True)
        for d in ("etc", "bin"):
            shutil.move(src / d, root / d)
        (root / "lib/mono").mkdir(parents=True)
        for d in ("4.5", "gac", "4.0"):
            if (src / "lib/mono" / d).exists():
                shutil.move(src / "lib/mono" / d, root / "lib/mono" / d)
        for f in (src / "lib").glob("*.dylib"):
            shutil.move(f, root / "lib" / f.name)
    for f in list((root / "bin").iterdir()) + [root / "etc/mono/config"]:
        if f.is_file() and not f.is_symlink() and f.stat().st_size < 65536:
            b = f.read_bytes()
            if b"@@HOMEBREW" in b:
                f.chmod(0o755)
                f.write_bytes(b.replace(f"@@HOMEBREW_CELLAR@@/mono/{ver}".encode(), str(root).encode())
                              .replace(b"@@HOMEBREW_PREFIX@@", str(root).encode()))
    for f in [root / "bin/mono-sgen", *root.glob("lib/*.dylib")]:
        f.chmod(0o755)
        sh("codesign", "-f", "-s", "-", f, stderr=subprocess.DEVNULL)
    (root / ".done").touch()
    return root


def fix_dylib(path, ident):
    sh("install_name_tool", "-id", f"@rpath/{ident}", path, stderr=subprocess.DEVNULL)
    subprocess.run(["install_name_tool", "-add_rpath", "@loader_path", path], stderr=subprocess.DEVNULL)
    sh("codesign", "-f", "-s", "-", path, stderr=subprocess.DEVNULL)


def ensure_libs():
    root = HOME / "lib"
    if (root / ".done").exists():
        return root
    root.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=HOME) as tmp:
        tmp = Path(tmp)
        print("downloading fnalibs-apple (SDL3, FNA3D, FAudio, Theorafile)", file=sys.stderr)
        fetch(FNALIBS, tmp / "fnalibs.zip")
        with zipfile.ZipFile(tmp / "fnalibs.zip") as z:
            for n in z.namelist():
                if n.startswith("osx/") and n.endswith(".dylib"):
                    (root / Path(n).name).write_bytes(z.read(n))
                    fix_dylib(root / Path(n).name, Path(n).name)
        (root / "libSDL3.dylib").symlink_to("libSDL3.0.dylib")
        for formula, lib in (("sdl2-compat", "libSDL2-2.0.0.dylib"), ("openal-soft", "libopenal.1.dylib")):
            print(f"downloading {formula}", file=sys.stderr)
            src, _ = brew_bottle(formula, tmp)
            shutil.copyfile((src / "lib" / lib).resolve(), root / lib)
            fix_dylib(root / lib, lib)
    if STEAM_API.exists():
        (root / "libsteam_api.dylib").unlink(missing_ok=True)
        (root / "libsteam_api.dylib").symlink_to(STEAM_API)
    (root / ".done").touch()
    return root


def ensure_fna(mono):
    root = HOME / "fna"
    if (root / ".done").exists():
        return root
    shutil.rmtree(root, ignore_errors=True)
    root.mkdir(parents=True)
    mcs = [str(mono / "bin/mono"), str(mono / "lib/mono/4.5/mcs.exe")]
    with tempfile.TemporaryDirectory(dir=HOME) as tmp:
        tmp = Path(tmp)
        print("building FNA and its XNA4 ABI shims", file=sys.stderr)
        sh("git", "clone", "-q", "--depth", "1", "--recursive", "--shallow-submodules", "https://github.com/FNA-XNA/FNA.git", tmp / "FNA")
        sh("git", "clone", "-q", "--depth", "1", "https://github.com/FNA-XNA/FNA.NetStub.git", tmp / "NetStub")
        mk = (tmp / "FNA/Makefile").read_text()
        srcs = [w for w in mk.split("SRC =", 1)[1].split("\n\n", 1)[0].replace("\\", " ").split()]
        res = [w for w in mk.split("RES =", 1)[1].split("\n\n", 1)[0].replace("\\", " ").split()]
        resdir = mk.split("RESDIR = ", 1)[1].split("\n", 1)[0]
        resname = mk.split("RESNAME = ", 1)[1].split("\n", 1)[0]
        res = [r.replace("$(RESDIR)", resdir).replace("$(RESNAME)", resname) for r in res]
        sh(*mcs, "-nologo", "-unsafe", "-langversion:4", "-optimize", "-target:library", f"-out:{root / 'FNA.dll'}", *srcs, *res, cwd=tmp / "FNA")
        shutil.copyfile(tmp / "FNA/app.config", root / "FNA.dll.config")
        stub = [str(p) for p in (tmp / "NetStub/src").rglob("*.cs")]
        sh(*mcs, "-nologo", "-target:library", f"-r:{root / 'FNA.dll'}", f"-out:{root / 'FNA.NetStub.dll'}", *stub)
        for cs in sorted((tmp / "FNA/abi").glob("*.cs")):
            sh(*mcs, "-nologo", "-target:library", f"-r:{root / 'FNA.dll'}", f"-r:{root / 'FNA.NetStub.dll'}",
               f"-out:{root / (cs.stem + '.dll')}", cs)
    (root / ".done").touch()
    return root


def ensure_dotnet(major):
    root = HOME / "dotnet"
    if list(root.glob(f"shared/Microsoft.NETCore.App/{major}.*")):
        return root
    root.mkdir(parents=True, exist_ok=True)
    script = root / "dotnet-install.sh"
    if not script.exists():
        fetch(DOTNET_INSTALL, script)
    print(f"installing .NET {major} runtime (osx-arm64)", file=sys.stderr)
    sh("bash", script, "--channel", f"{major}.0", "--runtime", "dotnet", "--architecture", "arm64",
       "--install-dir", root, "--no-path", stdout=subprocess.DEVNULL)
    return root


def mirror(game, out, skip):
    for rootdir, dirs, names in os.walk(game):
        rel = os.path.relpath(rootdir, game)
        dst = out / rel
        dst.mkdir(parents=True, exist_ok=True)
        for n in names:
            src = Path(rootdir) / n
            if rel == "." and n in skip:
                continue
            d = dst / n
            if d.exists() or d.is_symlink():
                d.unlink()
            info = cli_info(src) if n.lower().endswith((".dll", ".exe")) else None
            if info and not info["managed"]:
                continue
            if info or src.stat().st_size < 1 << 20:
                shutil.copy2(src, d)
            else:
                d.symlink_to(src)


def retarget_x64(out):
    for f in out.rglob("*"):
        if f.suffix.lower() in (".dll", ".exe") and not f.is_symlink():
            info = cli_info(f)
            if info and info["managed"] and info["machine"] == "x64":
                with open(f, "r+b") as fh:
                    fh.seek(0x3C)
                    pe, = struct.unpack("<I", fh.read(4))
                    fh.seek(pe + 4)
                    fh.write(struct.pack("<H", 0xAA64))


def link_libs(out, libs, det):
    aliases = {v: v for v in MAC_LIBS.values()}
    for lib, v in det["pinvoke"].items():
        if v["mac"] not in (None, "system"):
            base = lib[:-4] if lib.lower().endswith(".dll") else lib
            aliases.update(dict.fromkeys((lib, base + ".dll", base if base.startswith("lib") else f"lib{base}", f"{base}.dylib"), v["mac"]))
    for alias, target in aliases.items():
        d = out / alias
        if (libs / target).exists() and not d.exists():
            d.symlink_to(libs / target)


def setup(game, out):
    game, out = Path(game).resolve(), Path(out).resolve()
    if out == game or game in out.parents:
        sys.exit("out_dir must be outside the game directory")
    det = detect(str(game))
    if det["blockers"]:
        print(json.dumps(det, indent=2))
        sys.exit("cannot set up: " + "; ".join(det["blockers"]))
    out.mkdir(parents=True, exist_ok=True)
    HOME.mkdir(parents=True, exist_ok=True)
    libs = ensure_libs()
    rt = det["runtime"]
    entry = det["entry"]
    if rt["kind"] == "netcore":
        major = max(int(rt["version"].split(".")[0]), 6)
        dotnet = ensure_dotnet(major)
        rc = game / (entry[:-4] + ".runtimeconfig.json")
        skip = runtime_pack_files(rc) | {rc.name, rc.name.replace(".runtimeconfig.json", ".deps.json")}
        mirror(game, out, skip)
        retarget_x64(out)
        cfg = json.loads(rc.read_text())
        opts = cfg["runtimeOptions"]
        opts.pop("includedFrameworks", None)
        opts["framework"] = {"name": "Microsoft.NETCore.App", "version": f"{major}.0.0"}
        opts["rollForward"] = "LatestMajor" if int(rt["version"].split(".")[0]) < 6 else "LatestPatch"
        (out / rc.name).write_text(json.dumps(cfg, indent=2))
        cmd = f'export DOTNET_ROOT="{dotnet}"\nexec "{dotnet}/dotnet" "{out / entry}" "$@"'
    else:
        mono = ensure_mono()
        mirror(game, out, set())
        if det["framework"] in ("FNA", "XNA"):
            fna = ensure_fna(mono)
            for f in fna.iterdir():
                if f.suffix in (".dll", ".config"):
                    shutil.copy2(f, out / f.name)
        maps = "".join(f'\t<dllmap dll="{lib}" target="{libs / v["mac"]}"/>\n' for lib, v in det["pinvoke"].items() if v["mac"] not in (None, "system"))
        base = (mono / "etc/mono/config").read_text()
        (out / "y0-mono.config").write_text(base.replace("</configuration>", maps + "</configuration>"))
        cmd = f'exec "{mono}/bin/mono" --config "{out}/y0-mono.config" "{out / entry}" "$@"'
    link_libs(out, libs, det)
    run = out / "run.sh"
    run.write_text(f'#!/bin/bash\ncd "{out}"\n{cmd}\n')
    run.chmod(0o755)
    (out / "y0-detect.json").write_text(json.dumps(det, indent=2))
    print(out)


def main():
    if len(sys.argv) < 3 or sys.argv[1] not in ("detect", "setup", "run") or (sys.argv[1] == "setup" and len(sys.argv) < 4):
        sys.exit("usage: dotnet_port.py detect <game_dir> | setup <game_dir> <out_dir> | run <out_dir> [args]")
    if sys.argv[1] == "detect":
        print(json.dumps(detect(sys.argv[2]), indent=2))
    elif sys.argv[1] == "setup":
        setup(sys.argv[2], sys.argv[3])
    else:
        run = Path(sys.argv[2]) / "run.sh"
        os.execv("/bin/bash", ["/bin/bash", str(run), *sys.argv[3:]])


if __name__ == "__main__":
    main()
