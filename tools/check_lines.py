#!/usr/bin/env python3
"""Check line counts of all .hpp files in src directory."""
from pathlib import Path

src_dir = Path("src")
files = list(src_dir.rglob("*.hpp"))
large_files = []

for f in files:
    lines = len(f.read_text(encoding="utf-8").splitlines())
    if lines > 500:
        large_files.append((f.relative_to(src_dir), lines))

large_files.sort(key=lambda x: x[1], reverse=True)

if large_files:
    print("Files exceeding 500 lines:")
    for rel_path, lines in large_files:
        print(f"  {rel_path}: {lines} lines")
else:
    print("All files are under 500 lines.")
