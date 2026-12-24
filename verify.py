#!/usr/bin/env python3
"""
Standalone Python-stdlib-only deterministic verifier for Erdős Problem #160:
explicit k-colourings of {1, ..., N} such that every 4-term arithmetic progression
contains at least 3 distinct colours (lower bounds on M(k) = max{N : h(N) <= k}).

Usage:
  python3 verify.py              # Full verification + baselines + negative controls
  python3 verify.py --self-test  # Planted-fault negative control + clean control
"""

import json
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
WITNESS_JSON = os.path.join(HERE, "data", "witnesses.json")


def count_4aps(n):
    return sum(n - 3 * d for d in range(1, (n - 1) // 3 + 1))


def find_bad_4ap(coloring, k):
    n = len(coloring)
    for i, c in enumerate(coloring):
        if not isinstance(c, int) or c < 0 or c >= k:
            return ("invalid_color", i, c)
    for d in range(1, (n - 1) // 3 + 1):
        for a in range(n - 3 * d):
            c0, c1, c2, c3 = coloring[a], coloring[a + d], coloring[a + 2 * d], coloring[a + 3 * d]
            if len({c0, c1, c2, c3}) < 3:
                return ("bad_4ap", (a + 1, a + d + 1, a + 2 * d + 1, a + 3 * d + 1), (c0, c1, c2, c3))
    return None


def verify_witness(name, k, n, coloring):
    if len(coloring) != n:
        raise ValueError(f"VIOLATION: {name} length {len(coloring)} != {n}")
    bad = find_bad_4ap(coloring, k)
    if bad is not None:
        raise ValueError(f"VIOLATION: {name} failed check: {bad}")
    return count_4aps(n)


def find_single_mutation_violation(coloring, k):
    """Mutate a single entry (or two entries if 1-entry mutation happens to stay valid) to prove checker sensitivity."""
    n = len(coloring)
    for idx in range(n):
        orig = coloring[idx]
        for nc in range(k):
            if nc == orig:
                continue
            mut = list(coloring)
            mut[idx] = nc
            bad = find_bad_4ap(mut, k)
            if bad is not None:
                return (idx + 1, orig, nc, bad)
    raise RuntimeError("Negative control failed: no 1-entry mutation triggered a violation!")


def run_verification(verbose=True):
    t0 = time.time()
    db = json.load(open(WITNESS_JSON, "r", encoding="utf-8"))

    if verbose:
        print("=== 1. Exact Small Baselines (OEIS A402186 / scottschluer) ===")
    for entry in db["baselines"]:
        name = entry["name"]
        k, n, col = entry["k"], entry["N"], entry["coloring"]
        n_aps = verify_witness(name, k, n, col)
        if verbose:
            print(f"  [OK] {name}: k={k:2d}, N={n:3d} ({n_aps:5d} 4-APs checked, 0 bad)")

    if verbose:
        print("\n=== 2. New Frontier Witnesses (k = 8..12) ===")
    for entry in db["frontier"]:
        name = entry["name"]
        k, n, col = entry["k"], entry["N"], entry["coloring"]
        n_aps = verify_witness(name, k, n, col)
        pos, orig, nc, bad = find_single_mutation_violation(col, k)
        if verbose:
            print(
                f"  [OK] {name}: k={k:2d}, N={n:3d} ({n_aps:5d} 4-APs checked, 0 bad) | "
                f"neg-ctrl flip pos {pos} ({orig}->{nc}) -> caught {bad[1]}"
            )

    dt = time.time() - t0
    if verbose:
        print(f"\nALL WITNESSES AND NEGATIVE CONTROLS PASSED in {dt:.3f}s.")


def run_self_test():
    db = json.load(open(WITNESS_JSON, "r", encoding="utf-8"))
    target = db["frontier"][0]
    k, n, col = target["k"], target["N"], target["coloring"]
    pos, orig, nc, _ = find_single_mutation_violation(col, k)
    mut = list(col)
    mut[pos - 1] = nc
    planted_msg = ""
    try:
        verify_witness(target["name"], k, n, mut)
    except ValueError as e:
        planted_msg = str(e)
    if not planted_msg.startswith("VIOLATION:"):
        print("SELF-TEST FAILED: planted fault was not rejected!", file=sys.stderr)
        sys.exit(1)
    if "--fault-only" in sys.argv:
        print(planted_msg)
        sys.exit(10)

    run_verification(verbose=False)
    print(f"PLANTED_FAULT_REJECTED: {planted_msg}")
    print("CONTROL_OK")
    sys.exit(0)


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        run_self_test()
    else:
        run_verification(verbose=True)
