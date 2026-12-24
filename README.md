# Erdős Problem #160 — New Explicit Lower Bounds on $M(k)$ for $k = 8, \dots, 12$

> **Scope & Honesty Note:** This repository presents a **verified partial result** on finite colourings for Erdős Problem #160. Let $h(N)$ be the least number of colours needed to colour $\{1, \dots, N\}$ so that every 4-term arithmetic progression (4-AP) receives at least 3 distinct colours, and let $M(k) = \max\{N : h(N) \le k\}$. We improve $M(8)$ past the previous explicit record (`97` $\to$ **`98`**) and establish new explicit lower bounds for $M(9), M(10), M(11), M(12)$. The asymptotic growth of $h(N)$ remains **OPEN**.

## Summary of New Verified Frontier

| $k$ | Prior record (OEIS `A402186` / `scottschluer/erdos160` / EPAD `ehxfw0`) | **This work** | 4-APs verified | Ratio $M(k)/k^2$ |
|---:|---|---|---:|---:|
| 3 | $M(3) = 12$ (exact) | Reproduced ($N=12$) | 18 | 1.333 |
| 4 | $M(4) = 22$ (exact) | Reproduced ($N=22$) | 70 | 1.375 |
| 5 | $M(5) = 35$ (exact) | Reproduced ($N=35$) | 187 | 1.400 |
| 6 | $M(6) = 53$ (exact) | — | — | 1.472 |
| 7 | $M(7) \ge 76$ (`scottschluer`; EPAD `ehxfw0`: $70$) | From-scratch $N=71$ | 805 | — |
| **8** | $M(8) \ge 97$ (`scottschluer/erdos160`) | **$M(8) \ge 98$** (`h(98) <= 8`) | **1,552** | **1.531** |
| **9** | *(none tabulated)* | **$M(9) \ge 123$** (`h(123) <= 9`, from scratch) | **2,460** | **1.519** |
| **10** | *(none tabulated)* | **$M(10) \ge 154$** (`h(154) <= 10`, from scratch) | **3,876** | **1.540** |
| **11** | *(none tabulated)* | **$M(11) \ge 186$** (`h(186) <= 11`, from scratch) | **5,673** | **1.537** |
| **12** | *(none tabulated)* | **$M(12) \ge 224$** (`h(224) <= 12`, from scratch) | **8,251** | **1.556** |

*Provenance note:* The $k=9, 10, 11, 12$ colourings (`N=123, 154, 186, 224`) were discovered completely from scratch via an $O(1)$-incremental focused simulated annealing $N \to N+1$ ladder (`search/h160_clean_sa.cpp`). The $k=8, N=98$ witness was obtained by extending the public $k=8, N=97$ colouring of `scottschluer/erdos160` (`10.5281/zenodo.23473523`) via focused simulated annealing; we also include our independent from-scratch $k=7, N=71$ witness.

## Dual Independent Verification

1. **Pure Python stdlib verifier (`verify.py`, < 0.2 s, zero external dependencies):**
   - Verifies all baseline and frontier colourings by checking every 4-AP $(a, a+d, a+2d, a+3d) \subseteq \{1,\dots,N\}$ has $\ge 3$ distinct colours.
   - Runs a negative control on every new frontier witness: mutating a single entry triggers an explicit 2-coloured 4-AP violation.
   - Supports `python3 verify.py --self-test` (planted fault returns exit code 10 with `VIOLATION:`; clean control prints `CONTROL_OK`).
2. **Independent C++17 verifier (`verify_independent.cpp`):**
   - Reads the raw text files under `data/`, verifies every 4-AP using 32-bit colour bitmasks + `__builtin_popcount`, and verifies single-entry mutation negative controls on every witness.

```sh
python3 verify.py
python3 verify.py --self-test
g++ -O3 -std=c++17 verify_independent.cpp -o verify_independent && ./verify_independent
```

## Prior Work & Credits

- **OEIS `A402186`** (created Nov 14, 2026): Exact values of $h(n)$ for $n \le 53$ ($M(3)=12, M(4)=22, M(5)=35, M(6)=53$).
- **`scottschluer/erdos160`** (Oct 2026, Zenodo `10.5281/zenodo.23473523`): Certified SAT/LRAT proofs of $M(3)=12, M(4)=22, M(5)=35, M(6)=53$ and explicit witnesses $M(7) \ge 76$, $M(8) \ge 97$.
- **EPAD submissions:** `ehxfw0` ($h(70) \le 7$, Dec 24, 2026) and `pfau3b` (weighted counting certificate on $\{1,\dots,79\}$, Dec 21, 2026).

## Repository Layout

- `data/witnesses.json` & `data/*.txt` — Explicit $k$-colourings for $k=3,4,5,7,8,9,10,11,12$.
- `verify.py` — Standalone Python stdlib deterministic verifier (`--self-test` included).
- `verify_independent.cpp` — Independent C++17 bitmask verifier.
- `search/h160_clean_sa.cpp` — Reproducible $O(1)$-incremental focused SA ladder search.
- `constants.json` — Machine-readable summary of verified bounds and 4-AP counts.
- `logs/` — Verification logs from both independent verifiers.
- `SHA256SUMS` — SHA-256 integrity manifest.
