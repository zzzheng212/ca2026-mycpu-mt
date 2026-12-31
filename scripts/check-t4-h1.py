#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare the default T4 benchmark matrix with its HARTS=1 build."""

import argparse
import csv
import sys
from itertools import product
from pathlib import Path


COLUMNS = (
    "task,variant,arch,benchmark,cycles,instret,cpi,score,score_unit,"
    "run_cycles,run_instret,run_cpi,exit,hpm_cycles,hpm_instret,"
    "hpm1,hpm2,hpm3,hpm4,hpm5,hpm6,hpm7,hpm8"
).split(",")
KEY_COLUMNS = ("task", "variant", "arch", "benchmark")
VARIANTS = ("Stall", "Forward", "EarlyBranch")
ARCHS = ("rv32i_zicsr", "rv32im_zicsr")
BENCHMARKS = ("dhrystone", "duremark") + tuple(
    f"qrcode-{gf}-{ecc}"
    for gf in ("table", "bitwise")
    for ecc in ("L", "M", "Q", "H")
)
EXPECTED_KEYS = set(product(("T4",), VARIANTS, ARCHS, BENCHMARKS))


def load_csv(path):
    """Validate the schema and matrix, then index rows by workload identity."""
    rows = {}
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames != COLUMNS:
            raise ValueError(f"{path}: unexpected CSV header")
        for row in reader:
            line = reader.line_num
            if None in row or any(
                value is None or not value.strip() for value in row.values()
            ):
                raise ValueError(f"{path}:{line}: malformed or empty field")
            key = tuple(row[column] for column in KEY_COLUMNS)
            if key not in EXPECTED_KEYS:
                raise ValueError(f"{path}:{line}: unexpected workload: {key}")
            if key in rows:
                raise ValueError(f"{path}:{line}: duplicate workload: {key}")
            if row["exit"] != "0":
                raise ValueError(f"{path}:{line}: nonzero exit: {row['exit']}")
            rows[key] = row
    missing = EXPECTED_KEYS - rows.keys()
    if missing:
        raise ValueError(
            f"{path}: missing {len(missing)} workload(s), first: {min(missing)}"
        )
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path, help="Original T4 benchmark CSV")
    parser.add_argument("h1", type=Path, help="HARTS=1, SCHED=fixed benchmark CSV")
    args = parser.parse_args()
    try:
        baseline = load_csv(args.baseline)
        candidate = load_csv(args.h1)
    except (OSError, UnicodeError, csv.Error, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1

    differences = 0
    for key in sorted(EXPECTED_KEYS):
        for column in COLUMNS:
            before = baseline[key][column]
            after = candidate[key][column]
            if before != after:
                print(
                    f"FAIL: {key}: {column}: baseline={before!r}, h1={after!r}",
                    file=sys.stderr,
                )
                differences += 1
    if differences:
        print(f"FAIL: {differences} differing field(s)", file=sys.stderr)
        return 1
    print(f"PASS: {len(EXPECTED_KEYS)} workload rows match exactly")
    return 0


if __name__ == "__main__":
    sys.exit(main())