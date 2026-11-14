import collections
import json
import os
import random
import re
import sys

import harness
from y0pe import Image
from liftfn import FnLifter

OUT = harness.OUT
PROBE = bool(os.environ.get("Y0_MUT_PROBE"))

OPS = {
    "add_to_sub": (r"\)\+\(", ")-("),
    "branch_negate": (r"if\(\(F&", "if(!(F&"),
    "imm_plus_one": (None, None),
    "mask_narrow": (r"&0xffffffffULL\)\)", "&0xffffULL))"),
    "zf_to_sf": (r"\(F&Y0_ZF\)", "(F&Y0_SF)"),
}


def observable(src, pos):
    line = src[src.rfind("\n", 0, pos) + 1:src.find("\n", pos)]
    if line.startswith("{uint64_t _y0f") or line.startswith("c->rflags=") or line.startswith("c->rflags&="):
        return False
    return not re.search(r"\(c->(\w+)&0x[0-9a-f]+ULL\)\)\^\(\(c->\1&", line)


def mutate(src, rng):
    body_at = src.index("{") + 1
    choices = list(OPS)
    rng.shuffle(choices)
    for op in choices:
        if op == "imm_plus_one":
            sites = [m for m in re.finditer(r"0x([0-9a-f]+)ULL", src) if m.start() > body_at and int(m.group(1), 16) < 0x100000000 and observable(src, m.start())]
            if not sites:
                continue
            m = rng.choice(sites)
            if PROBE:
                ls = src.rfind("\n", 0, m.start()) + 1
                return op, src[:ls] + 'y0_trap(c,0,"probe");return;' + src[ls:]
            return op, src[:m.start()] + f"0x{int(m.group(1), 16) + 1:x}ULL" + src[m.end():]
        pat, rep = OPS[op]
        sites = [m for m in re.finditer(pat, src) if m.start() > body_at and observable(src, m.start())]
        if not sites:
            continue
        m = rng.choice(sites)
        if PROBE:
            ls = src.rfind("\n", 0, m.start()) + 1
            return op, src[:ls] + 'y0_trap(c,0,"probe");return;' + src[ls:]
        return op, src[:m.start()] + rep + src[m.end():]
    return None, src


def main(n=60, iters=100, seed=7):
    n, iters, seed = int(n), int(iters), int(seed)
    img = Image()
    fl = FnLifter(img)
    funcs, _, _ = img.functions()
    by_rva = {f["start"]: f for f in funcs}
    known = set(by_rva)
    leaf = json.load(open(os.path.join(OUT, "leaf_liftable.json")))
    rng = random.Random(seed)
    rng.shuffle(leaf)
    entries = []
    for e in leaf:
        if len(entries) >= n:
            break
        src, uns, k = fl.lift_function(by_rva[e["rva"]], known_starts=known)
        if uns or "y0_dispatch" in src or set(re.findall(r"\bf_([0-9a-f]+)\(c\)", src)) - {f"{e['rva']:x}"}:
            continue
        op, msrc = mutate(src, rng)
        if op is None:
            continue
        entries.append({"rva": e["rva"], "src": msrc, "insns": k, "name": op})
    tot, _, per = harness.run_campaign(img.mem, entries, iters, rng, tag="mut")
    by_op = collections.defaultdict(lambda: [0, 0])
    survivors = []
    for p in per:
        killed = p.get("hard_fail", 0) > 0
        by_op[p["name"]][0] += killed
        by_op[p["name"]][1] += 1
        if not killed:
            survivors.append((p["rva"], p["name"], p.get("bit_exact", 0), p.get("both_faulted", 0)))
    killed = sum(v[0] for v in by_op.values())
    rep = {"mutants": len(per), "killed": killed, "kill_rate_pct": round(100 * killed / max(1, len(per)), 1),
           "by_operator": {k: f"{v[0]}/{v[1]}" for k, v in by_op.items()},
           "survivors": survivors}
    with open(os.path.join(OUT, "mutation_probe.json" if PROBE else "mutation_results.json"), "w") as fh:
        json.dump(rep, fh, indent=1)
    print(json.dumps(rep, indent=1))


if __name__ == "__main__":
    main(*sys.argv[1:])
