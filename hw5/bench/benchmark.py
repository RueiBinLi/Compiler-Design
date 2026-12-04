#!/usr/bin/env python3
"""Measure the effect of the `-O` optimizer on the test programs.

For every test case the program is compiled twice (baseline and `-O`), then:
  * static  = number of RISC-V instructions in the generated .S file
  * dynamic = number of instructions executed on Spike inside the compiled
              functions (the runtime I/O helpers and the proxy kernel are
              excluded by filtering on the symbol ranges from `nm`)
Program output is compared to make sure both builds behave identically.

Run inside the course Docker image (needs riscv32-unknown-elf-* and spike):
    make && python3 bench/benchmark.py
"""

import re
import subprocess
import sys
import tempfile
from pathlib import Path

HW5 = Path(__file__).resolve().parent.parent
COMPILER = HW5 / "src" / "compiler"
CASES = HW5 / "test" / "test_cases"
IO_FILE = HW5 / "test" / "io.c"
PK = "/risc-v/riscv32-unknown-elf/bin/pk"


def run(cmd, stdin=b""):
    return subprocess.run(cmd, input=stdin, capture_output=True, check=False)


def static_count(asm: Path) -> int:
    count = 0
    for line in asm.read_text().splitlines():
        line = line.strip()
        if line and not line.startswith(".") and not line.endswith(":"):
            count += 1
    return count


def code_ranges(asm: Path, elf: Path):
    """Address ranges of the functions defined in the generated assembly."""
    names = set(re.findall(r"^\s*\.globl\s+(\w+)", asm.read_text(), re.M))
    ranges = []
    for line in run(["riscv32-unknown-elf-nm", "-S", "--defined-only", str(elf)]).stdout.decode().splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in "tT" and parts[3] in names:
            start, size = int(parts[0], 16), int(parts[1], 16)
            ranges.append((start, start + size))
    return ranges


def dynamic_count(elf: Path, ranges):
    result = run(["spike", "-l", "--isa=rv32gc", PK, str(elf)], b"123")
    pc = re.compile(rb"core\s+0: 0x([0-9a-f]+) ")
    executed = 0
    for line in result.stderr.splitlines():
        m = pc.match(line)
        if m:
            addr = int(m.group(1), 16)
            if any(lo <= addr < hi for lo, hi in ranges):
                executed += 1
    return executed, result.stdout


def measure(case: Path, workdir: Path, optimize: bool):
    out = workdir / ("O1" if optimize else "O0")
    out.mkdir(exist_ok=True)
    cmd = [str(COMPILER), str(case), "--save-path", str(out)] + (["-O"] if optimize else [])
    run(cmd)
    asm = out / f"{case.stem}.S"
    elf = out / f"{case.stem}.elf"
    if run(["riscv32-unknown-elf-gcc", str(asm), str(IO_FILE), "-o", str(elf)]).returncode != 0:
        return None
    executed, stdout = dynamic_count(elf, code_ranges(asm, elf))
    return static_count(asm), executed, stdout


def pct(before: int, after: int) -> str:
    return f"{(before - after) / before * 100:.1f}%" if before else "-"


def main() -> int:
    rows = []
    totals = [0, 0, 0, 0]
    with tempfile.TemporaryDirectory() as tmp:
        for case in sorted(CASES.glob("*.p")):
            base = measure(case, Path(tmp), optimize=False)
            opt = measure(case, Path(tmp), optimize=True)
            if base is None or opt is None:
                continue  # features the back end does not support (strings, reals)
            if base[2] != opt[2]:
                print(f"MISMATCH: {case.stem} prints different output with -O", file=sys.stderr)
                return 1
            rows.append((case.stem, base[0], opt[0], base[1], opt[1]))
            for i, v in enumerate((base[0], opt[0], base[1], opt[1])):
                totals[i] += v

    print("| Program | Static (base) | Static (-O) | Reduction | Executed (base) | Executed (-O) | Reduction |")
    print("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for name, s0, s1, d0, d1 in rows:
        print(f"| `{name}` | {s0} | {s1} | {pct(s0, s1)} | {d0} | {d1} | {pct(d0, d1)} |")
    s0, s1, d0, d1 = totals
    print(f"| **Total** | **{s0}** | **{s1}** | **{pct(s0, s1)}** | **{d0}** | **{d1}** | **{pct(d0, d1)}** |")
    return 0


if __name__ == "__main__":
    sys.exit(main())
