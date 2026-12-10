#!/usr/bin/env python3
"""Split a single-file Windhawk mod into WHAM modules (scan -> plan -> split).

    python tools/modularize/modularize.py <single.wh.cpp> --src src \
        --entry local@my-mod.wh.cpp --module-dir my_mod

The original text is only sliced, never reordered, so the WHAM output of the
result equals the input (see `tools/mods.py verify`). Domain names come from
FAMILIES in plan_modules.py; edit them to fit another mod.

A mod whose whole code sits in ONE top-level anonymous namespace (the usual
Windhawk single-file layout, e.g. dynamic-island-for-windows) cannot be split
unit by unit, because the scanner sees that namespace as a single unit. Use
--unwrap-namespace: the namespace's opening and closing lines are taken out
before the scan, and every module that came from its body is wrapped in
`namespace {` ... `}` again. Reopening the unnamed namespace inside one
translation unit is the same namespace, so the code means exactly what it meant.
"""
import argparse
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("source", help="the single-file mod (.wh.cpp) to split")
ap.add_argument("--src", default="src", help="source directory of the WHAM project")
ap.add_argument("--entry", required=True, help="entry file name to write under --src")
ap.add_argument("--module-dir", required=True, help="folder under --src for the modules")
ap.add_argument("--no-pragma-once", action="store_true")
ap.add_argument("--unwrap-namespace", action="store_true",
                help="split a mod whose code is one top-level `namespace {` block (see above)")
a = ap.parse_args()


def find_outer_namespace(path):
    """(open_line, close_line), 1-based, of the largest top-level `namespace {` block."""
    sys.path.insert(0, HERE)
    from scan_units import scan

    text = open(path, encoding="utf-8", newline="").read().replace("\r\n", "\n")
    units, lines = scan(text)
    best = None
    for s, e in units:
        for k in range(s - 1, min(e, s + 12)):
            if lines[k].strip() == "namespace {":
                if lines[e - 1].lstrip().startswith("}") and (best is None or e - k > best[1] - best[0]):
                    best = (k + 1, e)
                break
    if best is None:
        raise SystemExit("--unwrap-namespace: no top-level `namespace {` block found in " + path)
    return best


with tempfile.TemporaryDirectory() as tmp:
    units, plan = os.path.join(tmp, "units.json"), os.path.join(tmp, "plan.json")
    run = lambda *c: subprocess.run([sys.executable, *c], check=True)
    source, extra = a.source, ["--no-pragma-once"] if a.no_pragma_once else []
    if a.unwrap_namespace:
        open_line, close_line = find_outer_namespace(a.source)
        raw = open(a.source, encoding="utf-8", newline="").read()
        kept = raw.splitlines(keepends=True)
        del kept[close_line - 1]  # the closing brace first, so the opening line number stays valid
        del kept[open_line - 1]
        source = os.path.join(tmp, os.path.basename(a.source))
        with open(source, "w", encoding="utf-8", newline="") as f:
            f.write("".join(kept))
        # body lines in the numbering of the file without the two wrapper lines
        extra += ["--wrap-lines", str(open_line), str(close_line - 2)]
        print("outer namespace: lines %d..%d (body %d lines)" % (open_line, close_line, close_line - open_line - 1))
    run(os.path.join(HERE, "scan_units.py"), source, units)
    run(os.path.join(HERE, "plan_modules.py"), source, units, plan)
    run(os.path.join(HERE, "split_modules.py"), source, units, plan, a.src,
        "--entry", a.entry, "--module-dir", a.module_dir, *extra)
