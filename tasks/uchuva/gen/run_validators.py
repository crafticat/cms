#!/usr/bin/env python3
"""Compile each validator and run it against every test in its subtask.

Walks gen/GEN to figure out which testcase indices belong to which subtask
(via the #ST: markers — same logic as the italy_yaml loader), then runs the
matching validator on each input and reports any failures.

Exits non-zero if any input fails its subtask's validator.
"""

from __future__ import annotations

import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VAL_DIR = ROOT / "validators"
INP_DIR = ROOT / "input"
GEN_FILE = ROOT / "gen" / "GEN"
BIN_DIR = ROOT / "gen" / "_validator_bins"

CXX = os.environ.get("CXX", "g++")
CXXFLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra"]


def compile_validators() -> dict[int, Path]:
    BIN_DIR.mkdir(exist_ok=True)
    bins: dict[int, Path] = {}
    for src in sorted(VAL_DIR.glob("validator_*.cpp")):
        # subtask index = first integer in filename
        idx = int(''.join(c for c in src.stem if c.isdigit()))
        out = BIN_DIR / src.stem
        subprocess.run([CXX, *CXXFLAGS, str(src), "-o", str(out)], check=True)
        bins[idx] = out
    return bins


def parse_gen() -> list[int]:
    """Return list mapping testcase index -> subtask index."""
    mapping: list[int] = []
    subtask = -1
    for line in GEN_FILE.read_text().splitlines():
        s = line.strip()
        if not s:
            continue
        if s.startswith("#ST:"):
            subtask += 1
            continue
        if s.startswith("#") and not s.startswith("#COPY:"):
            continue
        mapping.append(subtask)
    return mapping


def main() -> int:
    bins = compile_validators()
    mapping = parse_gen()

    fails = 0
    by_subtask: dict[int, list[int]] = {}
    for tc, st in enumerate(mapping):
        by_subtask.setdefault(st, []).append(tc)

    for st, tcs in sorted(by_subtask.items()):
        if st not in bins:
            print(f"[skip] subtask {st}: no validator")
            continue
        print(f"[run]  subtask {st} ({len(tcs)} tests) -> {bins[st].name}")
        for tc in tcs:
            inp = INP_DIR / f"input{tc}.txt"
            r = subprocess.run([str(bins[st])], stdin=inp.open("rb"),
                               capture_output=True)
            if r.returncode != 0:
                fails += 1
                print(f"  FAIL test #{tc}: {r.stderr.decode().strip()}")
                print(f"        input: {inp.read_text().strip()[:120]}")

    if fails:
        print(f"\n{fails} failures")
        return 1
    print(f"\nall {len(mapping)} tests valid")
    return 0


if __name__ == "__main__":
    sys.exit(main())
