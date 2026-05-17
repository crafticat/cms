#!/usr/bin/env python3
"""Build input/output testcases from gen/GEN.

Usage:
    python3 gen/build_tests.py

Steps:
    1. Compile gen/generator.cpp and the model (sol/grader.cpp + sol/uchuva.cpp).
    2. Walk gen/GEN top-to-bottom. For each non-comment line: invoke generator
       with the line's argv; the stdout becomes input/inputI.txt.
       For "#COPY: <path>" lines: copy the file to input/inputI.txt.
       "#ST: <points>" and other "# ..." lines are skipped here (CMS reads them
       at import time).
    3. For each test, run the model on the input and store stdout as
       output/outputI.txt.
    4. Print the final test count so n_input in task.yaml can be updated.

If the generator exits with code 3 or 4 (rejected — out of bounds or test
fails its precondition like subtract-only-must-fail) we retry by incrementing
the seed argument (assumed to be the first integer after the mode). Up to 200
retries per line.
"""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent

GENERATOR_SRC = HERE / "generator.cpp"
GENERATOR_BIN = HERE / "generator"
MODEL_SRC = [ROOT / "sol" / "grader.cpp", ROOT / "sol" / "uchuva.cpp"]
MODEL_BIN = HERE / "model"

GEN_FILE = HERE / "GEN"
INPUT_DIR = ROOT / "input"
OUTPUT_DIR = ROOT / "output"
TASK_YAML = ROOT / "task.yaml"

CXX = os.environ.get("CXX", "g++")
CXXFLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra"]


def run(cmd, **kw):
    print("+", " ".join(map(str, cmd)))
    return subprocess.run(cmd, **kw)


def compile_all() -> None:
    run([CXX, *CXXFLAGS, str(GENERATOR_SRC), "-o", str(GENERATOR_BIN)], check=True)
    run([CXX, *CXXFLAGS, "-I", str(ROOT / "sol"),
         *map(str, MODEL_SRC), "-o", str(MODEL_BIN)], check=True)


def reset_dirs() -> None:
    for d in (INPUT_DIR, OUTPUT_DIR):
        if d.exists():
            shutil.rmtree(d)
        d.mkdir()


def reseed(argv: list[str]) -> list[str]:
    """Bump the first integer argv after the mode (assumed to be a seed)."""
    new = list(argv)
    for i in range(1, len(new)):
        try:
            v = int(new[i])
        except ValueError:
            continue
        new[i] = str(v + 7919)
        return new
    return new


def gen_input(argv: list[str], dest: Path) -> None:
    """Run generator with argv; write stdout to dest. Retry on exit codes 3/4."""
    attempts = 0
    while True:
        attempts += 1
        with dest.open("wb") as out:
            r = subprocess.run([str(GENERATOR_BIN), *argv], stdout=out)
        if r.returncode == 0:
            return
        if r.returncode in (3, 4) and attempts < 200:
            argv = reseed(argv)
            continue
        sys.exit(f"generator failed (rc={r.returncode}) on argv {argv} after {attempts} tries")


def run_model(inp: Path, out: Path) -> None:
    with inp.open("rb") as f_in, out.open("wb") as f_out:
        r = subprocess.run([str(MODEL_BIN)], stdin=f_in, stdout=f_out)
    if r.returncode != 0:
        sys.exit(f"model exited {r.returncode} on {inp}")


def parse_gen() -> list[tuple[str, list[str] | str]]:
    """Yield ('generate', argv) or ('copy', path) for each effective line."""
    out: list[tuple[str, list[str] | str]] = []
    with GEN_FILE.open() as f:
        for line in f:
            s = line.strip()
            if not s:
                continue
            if s.startswith("#ST:"):
                continue
            if s.startswith("#COPY:"):
                out.append(("copy", s.split(":", 1)[1].strip()))
                continue
            if s.startswith("#"):
                continue
            out.append(("generate", s.split()))
    return out


def update_task_yaml(n: int) -> None:
    text = TASK_YAML.read_text().splitlines(keepends=True)
    new = []
    for line in text:
        if line.lstrip().startswith("n_input:"):
            indent = line[: len(line) - len(line.lstrip())]
            new.append(f"{indent}n_input: {n}\n")
        else:
            new.append(line)
    TASK_YAML.write_text("".join(new))
    print(f"task.yaml: n_input set to {n}")


def main() -> None:
    compile_all()
    reset_dirs()

    entries = parse_gen()
    print(f"\ngen/GEN: {len(entries)} testcase entries")

    for idx, (kind, payload) in enumerate(entries):
        inp = INPUT_DIR / f"input{idx}.txt"
        out = OUTPUT_DIR / f"output{idx}.txt"
        if kind == "copy":
            src = ROOT / payload
            shutil.copy(src, inp)
        else:
            gen_input(payload, inp)
        run_model(inp, out)

    update_task_yaml(len(entries))
    print(f"\nGenerated {len(entries)} tests in input/ and output/.")


if __name__ == "__main__":
    main()
