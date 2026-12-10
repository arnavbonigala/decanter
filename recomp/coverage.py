import collections
import json
import os
import sys

import capstone
from capstone import x86_const as X

from y0pe import Image
from liftfn import FnLifter, CFLOW
from lift import Unsupported

OUT = os.environ.get("Y0_OUT") or os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "out")


def main(limit=None):
    img = Image()
    fl = FnLifter(img)
    funcs, n_rf, n_chunks = img.functions()
    if limit:
        funcs = funcs[:int(limit)]
    base = img.base
    iat = set(img.imports)
    md = fl.md

    total_fn = len(funcs)
    total_insn = 0
    lifted_fn = 0
    lifted_insn = 0
    leaf_fn = 0
    leaf_liftable = 0
    unsupported_mn = collections.Counter()
    unsupported_fn = 0
    err_fn = 0
    leaf_liftable_list = []
    for f in funcs:
        ranges = [(f["start"], f["end"])] + f.get("chunks", [])
        try:
            insns = []
            for b, e in ranges:
                insns += fl.disasm_range(b, e)
        except Unsupported:
            err_fn += 1
            continue
        n = len(insns)
        total_insn += n
        is_leaf = True
        has_import = False
        for i in insns:
            if i.mnemonic == "call":
                is_leaf = False
            if i.mnemonic in ("call", "jmp"):
                op = i.operands[0]
                if op.type == X.X86_OP_MEM and op.mem.base == X.X86_REG_RIP:
                    tgt = i.address + i.size + op.mem.disp
                    if tgt in iat:
                        has_import = True
                if op.type != X.X86_OP_IMM:
                    is_leaf = False
        if is_leaf:
            leaf_fn += 1
        try:
            _, uns, _ = fl.lift_function(f)
        except Exception as ex:
            err_fn += 1
            unsupported_mn["<exc>"] += 1
            continue
        if not uns:
            lifted_fn += 1
            lifted_insn += n
            if is_leaf and not has_import:
                leaf_liftable += 1
                size = sum(e - b for b, e in ranges)
                leaf_liftable_list.append({"rva": f["start"], "size": size, "insns": n})
        else:
            unsupported_fn += 1
            for _, mn, _ in uns:
                unsupported_mn[mn] += 1

    leaf_liftable_list.sort(key=lambda x: x["insns"])
    rep = {
        "functions_total": total_fn,
        "instructions_total": total_insn,
        "functions_fully_lifted": lifted_fn,
        "functions_fully_lifted_pct": round(100 * lifted_fn / total_fn, 2),
        "instruction_coverage_pct": round(100 * lifted_insn / total_insn, 2) if total_insn else 0,
        "leaf_functions": leaf_fn,
        "leaf_liftable_no_imports": leaf_liftable,
        "functions_with_unsupported": unsupported_fn,
        "functions_decode_error": err_fn,
        "unsupported_mnemonics_ranked": unsupported_mn.most_common(60),
    }
    with open(os.path.join(OUT, "coverage.json"), "w") as fh:
        json.dump(rep, fh, indent=1)
    with open(os.path.join(OUT, "leaf_liftable.json"), "w") as fh:
        json.dump(leaf_liftable_list, fh)
    print(json.dumps(rep, indent=1))


if __name__ == "__main__":
    main(*sys.argv[1:])
