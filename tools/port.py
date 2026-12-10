import argparse
import fcntl
import filecmp
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PY = os.path.join(ROOT, ".venv", "bin", "python")

ANTICHEAT = {
    "easyanticheat": "Easy Anti-Cheat", "battleye": "BattlEye", "beclient": "BattlEye", "vgc": "Vanguard",
    "xigncode": "XIGNCODE3", "nprotect": "nProtect", "gameguard": "nProtect GameGuard", "denuvo-anticheat": "Denuvo Anti-Cheat",
    "eac_launcher": "Easy Anti-Cheat", "start_protected_game": "Easy Anti-Cheat", "mhyprot": "mhyprot", "ace-base": "ACE",
}
REDIST = re.compile(r"^(vcruntime|ucrtbase|api-ms-win-|d3dcompiler_|xinput|x3daudio|xaudio|d3dx|dxcompiler|dxil|"
                    r"unitycrashhandler|crashreport|crashpad|mono-2\.0|monoposixhelper|steam_api|steamclient|galaxy|libcef|chrome_elf|"
                    r"vuplexwebview|d3d12core|d3d12sdklayers|openvr_api|openxr_loader|discord_game_sdk|nvngx|amd_fidelityfx|gfsdk|nvtt|"
                    r"bink2w64|granny2_x64|fmod|fmodstudio|wwise)", re.I)
SKIP_DIRS = re.compile(r"(^|/)(_CommonRedist|redist|directx|vcredist|dotnet|EasyAntiCheat|BattlEye|__Installer|"
                       r"Engine/Binaries/ThirdParty/(DbgHelp|Windows/DirectX|Windows/XAudio)|CEF|cef|VuplexWebViewChromium)(/|$)", re.I)


def pe_info(path):
    try:
        with open(path, "rb") as f:
            h = f.read(4096)
    except OSError:
        return None
    if h[:2] != b"MZ" or len(h) < 0x40:
        return None
    pe = struct.unpack_from("<I", h, 0x3C)[0]
    if pe + 24 + 240 > len(h) or h[pe:pe + 4] != b"PE\0\0":
        return None
    machine, = struct.unpack_from("<H", h, pe + 4)
    ch, = struct.unpack_from("<H", h, pe + 22)
    opt = pe + 24
    magic, = struct.unpack_from("<H", h, opt)
    dirs = opt + (112 if magic == 0x20B else 96)
    clr = struct.unpack_from("<II", h, dirs + 14 * 8) if dirs + 15 * 8 <= len(h) else (0, 0)
    base = struct.unpack_from("<Q", h, opt + 24)[0] if magic == 0x20B else struct.unpack_from("<I", h, opt + 28)[0]
    reloc = struct.unpack_from("<II", h, dirs + 5 * 8)[1] if dirs + 6 * 8 <= len(h) else 0
    return {"machine": machine, "dll": bool(ch & 0x2000), "managed": clr[0] != 0, "low_fixed": base < 1 << 32 and (not reloc or bool(ch & 1))}


def scan(game):
    exes, dlls, ac = [], [], set()
    for d, subs, files in os.walk(game):
        rel_d = os.path.relpath(d, game).replace("\\", "/")
        low = rel_d.lower()
        for k, v in ANTICHEAT.items():
            if k in low:
                ac.add(v)
        if SKIP_DIRS.search(rel_d):
            subs[:] = []
            continue
        for f in files:
            lf = f.lower()
            for k, v in ANTICHEAT.items():
                if lf.startswith(k):
                    ac.add(v)
            if not lf.endswith((".exe", ".dll")):
                continue
            p = os.path.join(d, f)
            info = pe_info(p)
            if not info:
                continue
            rel = os.path.relpath(p, game)
            item = {"path": rel, "size": os.path.getsize(p), "machine": info["machine"], "managed": info["managed"], "low_fixed": info["low_fixed"]}
            (dlls if lf.endswith(".dll") else exes).append(item)
    return exes, dlls, sorted(ac)


def detect_engine(game, exes, dlls):
    names = {os.path.basename(x["path"]).lower() for x in exes + dlls}
    top = os.listdir(game)
    data = [t for t in top if t.endswith("_Data") and os.path.isdir(os.path.join(game, t))]
    if "unityplayer.dll" in names or data:
        if "gameassembly.dll" in names:
            return "unity-il2cpp", data
        return "unity-mono", data
    if any(x["path"].replace("\\", "/").lower().find("/binaries/win64/") >= 0 and x["path"].lower().endswith("-shipping.exe") for x in exes):
        return "unreal", data
    low = {t.lower() for t in top}
    if any(t.endswith(".pck") for t in low):
        return "godot", data
    if "data.win" in low:
        return "gamemaker", data
    if "love.dll" in names:
        return "love2d", data
    if "nw.dll" in names or "package.nw" in low:
        return "nwjs", data
    if "sdl2.dll" in names or "sdl3.dll" in names:
        return "sdl", data
    return "custom", data


def pick_exe(game, exes, engine, data):
    root = [x for x in exes if "/" not in x["path"].replace("\\", "/")]
    bad = re.compile(r"(crash|launcher|unins|setup|redist|report|helper|updater|vc_redist|dxsetup|cleanup)", re.I)
    if engine == "unreal":
        ship = [x for x in exes if x["path"].lower().endswith("-shipping.exe")]
        if ship:
            return max(ship, key=lambda x: x["size"])
    if engine.startswith("unity") and data:
        stem = data[0][:-5]
        for x in root:
            if os.path.splitext(x["path"])[0] == stem:
                return x
    cands = [x for x in (root or exes) if not bad.search(os.path.basename(x["path"]))]
    return max(cands or root or exes, key=lambda x: x["size"]) if (cands or root or exes) else None


def plan(game):
    exes, dlls, ac = scan(game)
    engine, data = detect_engine(game, exes, dlls)
    exe = pick_exe(game, exes, engine, data)
    lift = []
    skipped = []
    for d in dlls:
        b = os.path.basename(d["path"])
        if d["machine"] != 0x8664 or d["managed"] or REDIST.match(b):
            skipped.append(d["path"])
            continue
        lift.append(d)
    p = {
        "game_dir": os.path.abspath(game),
        "engine": engine,
        "anticheat": ac,
        "exe": exe["path"] if exe else None,
        "exe_machine": hex(exe["machine"]) if exe else None,
        "lift_dlls": [d["path"] for d in sorted(lift, key=lambda d: d["path"].lower())],
        "skipped_dlls": skipped,
        "lift_mb": round(sum(d["size"] for d in lift) / 2**20 + (exe["size"] / 2**20 if exe else 0), 1),
    }
    blockers = []
    if ac:
        blockers.append("kernel anti-cheat: " + ", ".join(ac))
    if not exe:
        blockers.append("no executable found")
    elif exe["machine"] != 0x8664:
        blockers.append("32-bit executable (only x86-64 is supported)")
    elif exe.get("low_fixed"):
        blockers.append("executable is fixed below 4 GB with no relocations; macOS on Apple Silicon reserves that range, so it needs the guest address translation planned for 32-bit")
    p["blockers"] = blockers
    return p


def sh(cmd, log, env=None, cwd=None):
    with open(log, "a") as fh:
        fh.write("$ " + " ".join(cmd) + "\n")
        fh.flush()
        r = subprocess.run(cmd, stdout=fh, stderr=subprocess.STDOUT, env=env, cwd=cwd)
    return r.returncode


VCREDIST = os.path.expanduser("~/Games/deps/vcredist")
VC_LIFT = ("msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll", "concrt140.dll")


def vc_deps(paths):
    import pefile
    have = {os.path.basename(x).lower() for x in paths}
    todo, extra = list(paths), []
    while todo:
        try:
            pe = pefile.PE(todo.pop(), fast_load=True)
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        except Exception:
            continue
        for d in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
            n = d.dll.decode(errors="replace").lower()
            src = os.path.join(VCREDIST, n)
            if n in VC_LIFT and n not in have and os.path.exists(src):
                have.add(n)
                extra.append(src)
                todo.append(src)
    return extra


def build(p, out, log):
    game = p["game_dir"]
    env = dict(os.environ)
    env["Y0_EXE"] = os.path.join(game, p["exe"])
    dlls = [os.path.join(game, d) for d in p["lift_dlls"]]
    if p["engine"] == "unity-mono":
        dlls = [d for d in dlls if os.path.basename(d).lower() != "unityplayer.dll"]
        up = os.path.join(game, "UnityPlayer.dll")
        if os.path.exists(up):
            dlls.insert(0, up)
    extra = vc_deps([env["Y0_EXE"]] + dlls)
    if extra:
        dd = os.path.join(out, "build", "dlls")
        os.makedirs(dd, exist_ok=True)
        for x in extra:
            shutil.copy2(x, dd)
        dlls += extra
    env["Y0_DLLS"] = os.pathsep.join(dlls)
    env["Y0_OUT"] = out
    os.makedirs(out, exist_ok=True)
    t = time.time()
    ld, prev = os.path.join(out, "lifted"), os.path.join(out, "lifted.prev")
    shutil.rmtree(prev, ignore_errors=True)
    if os.path.isdir(ld):
        os.replace(ld, prev)
    if sh(["nice", "-n", "10", PY, "recomp/emit.py"], log, env, ROOT):
        return "lift failed", 0
    lifted = sorted(f for f in os.listdir(ld) if f.startswith("shard_"))
    if sh([PY, "tools/fix_labels.py"] + [os.path.join(ld, f) for f in lifted], log, None, ROOT):
        return "label fix failed", 0
    if sh([PY, "tools/split_shards.py", ld], log, None, ROOT):
        return "shard split failed", 0
    for f in os.listdir(ld):
        a, b = os.path.join(ld, f), os.path.join(prev, f)
        if os.path.exists(b) and filecmp.cmp(a, b, shallow=False):
            st = os.stat(b)
            os.utime(a, ns=(st.st_atime_ns, st.st_mtime_ns))
    shutil.rmtree(prev, ignore_errors=True)
    jobs = os.environ.get("Y0_JOBS", "4")
    lock = open(os.path.join(ROOT, "out", ".host-build.lock"), "w")
    fcntl.flock(lock, fcntl.LOCK_EX)
    if sh(["nice", "-n", "15", "make", "-s", f"-j{jobs}", "game", f"GAME_OUT={out}"], log, None, os.path.join(ROOT, "host")):
        return "compile failed", 0
    return None, time.time() - t


def runtime_env(p, log):
    env = {}
    if p["engine"] == "unity-mono":
        r = subprocess.run([os.path.join(ROOT, "tools", "unity_runtime.sh"), p["game_dir"]], capture_output=True, text=True)
        with open(log, "a") as fh:
            fh.write(r.stdout + r.stderr)
        if r.returncode:
            return None
        env["Y0_MONO_DIR"] = r.stdout.strip().splitlines()[-1]
    return env


def smoke(p, out, secs, log, shot, extra=()):
    renv = runtime_env(p, log)
    if renv is None:
        return {"result": "runtime setup failed"}
    env = dict(os.environ, **renv)
    env["Y0_EXE_NAME"] = p["exe"].replace("\\", "/")
    env.setdefault("Y0_HEADLESS", "1")
    env.setdefault("Y0_NO_DISCORD", "1")
    env.setdefault("Y0_MUTE", "1")
    env["Y0_SHOT"] = shot
    if os.path.exists(shot):
        os.remove(shot)
    args = ["-screen-fullscreen", "0", "-screen-width", "1280", "-screen-height", "720"] if p["engine"].startswith("unity") else ["-windowed", "-ResX=1280", "-ResY=720"] if p["engine"] == "unreal" else []
    env["Y0_ARGS"] = " ".join(args + (["-logFile", "-"] if p["engine"].startswith("unity") else []) + list(extra))
    run_log = os.path.join(os.path.dirname(log), "run.log")
    with open(run_log, "w") as fh:
        proc = subprocess.Popen([os.path.join(out, "build", "y0game"), p["game_dir"]], stdout=fh, stderr=subprocess.STDOUT, env=env)
        t0 = time.time()
        while proc.poll() is None and time.time() - t0 < secs:
            time.sleep(1)
        alive = proc.poll() is None
        if alive:
            proc.kill()
            proc.wait()
    text = open(run_log, errors="replace").read()
    fps = [float(m) for m in re.findall(r"\[y0 (?:d3d|present)\] ([0-9.]+) fps", text)]
    fatal = re.findall(r"\[y0 (?:fatal|crash)\][^\n]*", text)
    missing = sorted(set(re.findall(r"unimplemented import ([\w.]+![\w#]+)", text)))
    traps = sorted(set(re.findall(r"unsupported:[\w ]+", text)))
    com = sorted(set(re.findall(r"\[y0 com\] unimplemented ([^\n]+)", text)))
    if alive and (fps or os.path.exists(shot)):
        result = "runs"
    elif alive:
        result = "alive, no frames"
    else:
        result = "crashed" if fatal else f"exited ({proc.returncode})"
    return {"result": result, "seconds": round(time.time() - t0), "fps_median": sorted(fps)[len(fps) // 2] if fps else None,
            "first_fatal": fatal[0] if fatal else None, "missing_imports": missing, "lifter_traps": traps, "missing_com": com[:20], "screenshot": os.path.exists(shot)}


def main():
    ap = argparse.ArgumentParser(description="Recompile a Windows game folder into a native macOS build and smoke test it")
    ap.add_argument("game", help="folder containing the Windows build")
    ap.add_argument("--name", help="short id for the report and build folders")
    ap.add_argument("--work", default=os.path.join(ROOT, "out", "ports"), help="where builds and reports go")
    ap.add_argument("--plan-only", action="store_true")
    ap.add_argument("--no-build", action="store_true", help="reuse an existing build")
    ap.add_argument("--seconds", type=int, default=90, help="smoke test length")
    ap.add_argument("--args", default="", help="extra command-line arguments for the game")
    a = ap.parse_args()
    name = a.name or re.sub(r"[^a-z0-9]+", "-", os.path.basename(os.path.abspath(a.game)).lower()).strip("-")
    work = os.path.join(a.work, name)
    os.makedirs(work, exist_ok=True)
    log = os.path.join(work, "port.log")
    p = plan(a.game)
    report = {"name": name, "plan": p, "time": time.strftime("%Y-%m-%d %H:%M")}
    if a.plan_only or p["blockers"]:
        report["result"] = "blocked: " + "; ".join(p["blockers"]) if p["blockers"] else "planned"
    else:
        out = os.path.join(work, "build")
        err = None
        if not a.no_build:
            err, secs = build(p, out, log)
            report["build_seconds"] = round(secs)
        if err:
            report["result"] = err
        else:
            report.update(smoke(p, out, a.seconds, log, os.path.join(work, "shot.png"), a.args.split()))
    with open(os.path.join(work, "report.json"), "w") as fh:
        json.dump(report, fh, indent=1)
    print(json.dumps({k: v for k, v in report.items() if k != "plan"} | {"engine": p["engine"], "exe": p["exe"], "lift_dlls": len(p["lift_dlls"]), "lift_mb": p["lift_mb"]}, indent=1))


if __name__ == "__main__":
    main()
