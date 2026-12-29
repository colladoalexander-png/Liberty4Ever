#!/usr/bin/env python3
"""Names crash-report offsets (tools/rexglue016/symbolize.txt) with the unstripped
libraries of an APK build, so a crash on the phone can be read in the build log."""
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
symbolizer = sys.argv[1]
folders = [root / "out/gta4-016", *sorted((root / "glue/rexglue-0.16/out").glob("*"))]
for line in (root / "tools/rexglue016/symbolize.txt").read_text().splitlines():
    line = line.strip()
    if not line or line.startswith("#"):
        continue
    name, offset = line.split()
    matches = [p for folder in folders for p in folder.rglob(name) if "CMakeFiles" not in p.parts]
    if not matches:
        print(f"{name} {offset}: library not found")
        continue
    result = subprocess.run([symbolizer, "--demangle", "--inlining",
                             f"--obj={matches[0]}", offset], capture_output=True, text=True)
    print(f"== {name} {offset}")
    print(result.stdout.strip() or result.stderr.strip())
