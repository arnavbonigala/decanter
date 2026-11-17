import argparse, collections, json, os, re, subprocess, sys

CRT = re.compile(r"^(msvcp\d*|vcruntime\d*(_\d)?|ucrtbase|api-ms-win-crt-.*|msvcr\d+|vccorlib\d*|concrt\d*|vcomp\d*|mfc\d+u?)d?(_\d)?$")
ANTICHEAT = re.compile(r"valorant|genshin|sea of thieves|rocketleague|fortnite|apex|pubg|rainbow|call of duty|warzone|marvelrivals|the first descendant|overwatch|f1 25|counter-strike", re.I)
TOOLS = re.compile(r"d3d12core|d3d12sdklayers|unins\d*|redist|setup|install|crash|dxweb|quicksfv|webhelper|cefsubprocess|zfgamebrowser|upload_crash|launcher|vconsole|uninstall|dowser|nodvd", re.I)
FALLBACK = re.compile(r"^(api-ms-win-|ext-ms-win-|kernelbase$|vcruntime|ucrtbase$|msvcrt$)")
OWNED = re.compile(r"^(ext-ms-win-dx-.*|d3d\d*|dxgi|d3dcompiler_\d+|d3dx\d*_\d+|vulkan-1|dxcore|mmdevapi|xaudio2_\d+.*|x3daudio\d_\d|audioses|dsound)$")

def base(d):
    return d.lower().split(".")[0]

def host_exports(path):
    out = subprocess.run([path], env=dict(os.environ, Y0_LIST_EXPORTS="1"), capture_output=True, text=True, check=True).stdout
    by_dll, names = collections.defaultdict(set), set()
    for line in out.splitlines():
        d, n = line.split("!", 1)
        by_dll[base(d)].add(n)
        names.add(n)
    return by_dll, names

def implemented(by_dll, names, dll, fn):
    b = base(dll)
    return fn in by_dll.get(b, ()) or (bool(FALLBACK.match(b)) and fn in names)

def game_imports(files):
    own = {base(re.split(r"[\\\\/]", p)[-1]) for p in files}
    imp = collections.defaultdict(set)
    for p, f in files.items():
        if f.get("machine") != 0x8664 or TOOLS.search(p):
            continue
        for d, fns in f.get("imports", {}).items():
            b = base(d)
            if b in own or CRT.match(b) or not b:
                continue
            for fn in fns:
                imp[b].add(fn)
    return imp

def load(scan_paths, weights):
    games = {}
    for sp in scan_paths:
        for root, files in json.load(open(sp)).items():
            name = root.replace("\\", "/").rstrip("/").split("/")[-1]
            key = "/".join(root.replace("\\", "/").rstrip("/").split("/")[-2:]) if "engines" in sp else name
            if ANTICHEAT.search(name) or not files:
                continue
            imp = game_imports(files)
            if imp:
                games[key] = (imp, weights.get(key, weights.get(key.split("/")[0], 1.0)))
    return games

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default=os.path.join(os.path.dirname(__file__), "../out/build/y0host"))
    ap.add_argument("--weights", help="JSON {game or engine: weight}")
    ap.add_argument("--top", type=int, default=60)
    ap.add_argument("--all", action="store_true", help="count Direct3D, Vulkan and audio-device imports too")
    ap.add_argument("--json")
    ap.add_argument("--ordinals", help="JSON {dll: {ordinal: name}} to label ordinal imports")
    ap.add_argument("scans", nargs="+")
    a = ap.parse_args()
    by_dll, names = host_exports(a.host)
    weights = json.load(open(a.weights)) if a.weights else {}
    games = load(a.scans, weights)
    miss = collections.defaultdict(list)
    rows = []
    for g, (imp, w) in sorted(games.items()):
        total = sum(len(v) for d, v in imp.items() if a.all or not OWNED.match(d))
        m = [(d, fn) for d, fns in imp.items() if a.all or not OWNED.match(d) for fn in fns if not implemented(by_dll, names, d, fn)]
        for k in m:
            miss[k].append(g)
        rows.append((g, w, total, len(m)))
    print("%-44s %6s %7s %7s" % ("game", "weight", "imports", "missing"))
    for g, w, t, m in rows:
        print("%-44s %6.1f %7d %7d" % (g, w, t, m))
    tw = sum(r[1] for r in rows)
    full = [r for r in rows if not r[3]]
    print("\nfully covered: %d/%d games, weight %.1f/%.1f" % (len(full), len(rows), sum(r[1] for r in full), tw))
    ords = json.load(open(a.ordinals)) if a.ordinals else {}
    label = lambda d, fn: d + "!" + fn + ("(%s)" % ords[d][fn[1:]] if fn[:1] == "#" and fn[1:] in ords.get(d, {}) else "")
    ranked = sorted(miss.items(), key=lambda kv: (-sum(games[g][1] for g in kv[1]), -len(kv[1]), kv[0]))
    print("\n%-56s %6s %5s" % ("missing import", "weight", "games"))
    for (d, fn), gs in ranked[:a.top]:
        print("%-56s %6.1f %5d" % (label(d, fn), sum(games[g][1] for g in gs), len(gs)))
    print("\n%d distinct missing imports" % len(ranked))
    if a.json:
        json.dump({"games": [dict(zip(("game", "weight", "imports", "missing"), r)) for r in rows],
                   "missing": [{"import": label(d, fn), "weight": sum(games[g][1] for g in gs), "games": gs} for (d, fn), gs in ranked]},
                  open(a.json, "w"), indent=1)

if __name__ == "__main__":
    main()
