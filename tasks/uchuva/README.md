# Uchuva (שלפח) — ILOI 2026 task package

A function-based batch task for the [ioi-isr/cms] fork, packaged in
`italy_yaml` format and ready to be imported via:

```sh
python3 cmscontrib/ImportTask.py -L italy_yaml /path/to/Uchuva
```

## Problem

Display starts at U. At turn t the bottom of the screen shows
`p_t = P[(t-1) mod N]`, a power of two; the contestant chooses + or − to add
or subtract it. Find the minimum number of turns to bring the display to 0,
or return `-1` if impossible.

Contestants implement:

```cpp
long long uchuva(int U, int N, std::vector<long long> P);
```

Bounds: `1 ≤ U ≤ 10^9`, `1 ≤ N ≤ 10^5`, `P[i] = 2^E` with `0 ≤ E ≤ 40`.

## Subtasks  (sum = 100)

| # | Pts | Constraint                                              |
|---|-----|---------------------------------------------------------|
| 1 |   3 | N = 1                                                   |
| 2 |   4 | subtract-only suffices whenever zeroable                |
| 3 |  21 | N = 2                                                   |
| 4 |  35 | zeroable instances solvable in ≤ 1000 turns             |
| 5 |  37 | full constraints                                        |

Plus the 15% partial-credit rule from the statement: a solver that returns
`-1` on every impossible test and any non-(-1) value on every solvable test
gets 15% of each subtask.

## Layout

```
.
├── task.yaml                # CMS task config: batch+grader, n_input=139
├── statement/statement.pdf  # exported from Uchuva.docx via soffice
├── sol/                     # model solution + grader
│   ├── grader.cpp           # reads stdin, calls uchuva(), prints result
│   ├── uchuva.h             # function declaration shared with contestant
│   └── uchuva.cpp           # period-2N cycle binary-search model
├── gen/
│   ├── generator.cpp        # argv-driven, 8 modes (see source header)
│   ├── GEN                  # test plan: invocations grouped by #ST: marker
│   ├── build_tests.py       # compile + walk GEN -> write input/* output/*
│   └── run_validators.py    # compile validators + run each on its subtask
├── validators/              # one per subtask; per-test runtime checks
│   ├── validator_0.cpp      # samples: global bounds only
│   ├── validator_1.cpp      # N = 1
│   ├── validator_2.cpp      # subtract-only suffices OR impossible
│   ├── validator_3.cpp      # N = 2
│   ├── validator_4.cpp      # feasible at some T ≤ 1000 OR impossible
│   └── validator_5.cpp      # global bounds (full subtask)
├── input/  input0..138.txt  # generated test inputs
├── output/ output0..138.txt # canonical outputs from sol/
└── att/                     # contestant attachments + sample I/O
```

## Reproducing the test data

```sh
python3 gen/build_tests.py      # regenerates input/*.txt + output/*.txt
python3 gen/run_validators.py   # checks every input against its subtask
```

`build_tests.py` keeps `task.yaml`'s `n_input` field in sync with the actual
testcase count.

## Notes on the model

The reformulation is: start every turn at `-`, then a "+ sign at exponent e"
contributes `2^{e+1}` to the cumulative result. Zeroing the display thus
becomes a subset-sum-of-powers-of-2 problem with target
`V = (S(T) − U) / 2`, decidable via a single bit-carry sweep.

Then for each `r ∈ [0, 2N)`, the feasibility of `T = k·2N + r` is monotone
in `k` (extending T by `2N` lets you add one `+`-cycle and one `−`-cycle for
zero net change), so the minimum `k` is found by binary search per residue.
The answer is the minimum over all residues of `k_r · 2N + r`.

Known corner not covered by the model's `K_max` bound: "sparse cycle" inputs
(min P = 1, all other P = 2^40) where U ≈ 10^9. These have `T_min` on the
order of 10^14 and were intentionally excluded from `gen/GEN` rather than
slowing the model below the 1 s TL.
