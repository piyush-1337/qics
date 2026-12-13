# When does reusing a Clifford circuit beat recompiling it?

On an Intel i5-12450HX, adaptive reuse beat direct Stim on all 432 sampled traces with one, two, or eight gate edits per variant. Direct Stim won all 108 traces with 64 edits when bypass was disabled. Batch size mattered even for the same two-edit workload. At one worker, increasing the number of siblings from four to sixteen raised the speedup from 3.95× to 8.21×.

## Experiment

Each batch starts from a Clifford circuit and produces siblings by toggling gate slots. The first sibling becomes the reference for the next batch. QICS can replay the edits accumulated since compilation, update the affected cached corrections, or rebuild. Four fixed strategies provide comparisons: compile every candidate with Stim, keep the initial reference, rebuild periodically, or maintain the cache after every accepted change.

The main sweep covered 18 CliffordOpt circuits, three from each of six Hamiltonian graph families. Each record ran with three seeds, five workload shapes, and one or four workers. All strategies processed the same trace and returned owned, signed X and Z generator images. Before timing, the harness checked cached candidates against direct Stim. The five timed trials rotated strategy order and included initial compilation, maintenance, evaluation and output copies. Input parsing, trace generation and correctness checks ran outside the timer.

| Variants per batch | Edits per variant | Direct time / adaptive time, 1 worker | Direct time / adaptive time, 4 workers |
|---|---:|---:|---:|
| 1 | 1 | 2.76× | 2.77× |
| 4 | 2 | 3.95× | 1.52× |
| 16 | 2 | 8.21× | 3.94× |
| Alternating 4 and 32 | 8 | 3.07× | 1.45× |
| 8 | 64 | 0.55× | 0.34× |

Each cell is the geometric mean of 54 paired ratios of median elapsed times. Ratios above one favor adaptive reuse. Direct Stim can evaluate siblings in parallel, while cache preparation and maintenance run serially. At four workers and four siblings, adaptive beat direct on all 54 two-edit traces, yet came within 10% of the fastest fixed strategy or beat it on only 21. The choice among reuse strategies still matters. [Full sweep and sampling method](../benchmarks/README.md#hamiltonian-graph-families)

## Choosing a policy

- **Repeated sparse edits.** Eager adaptive reuse worked best relative to direct Stim when many siblings shared a reference. A single sibling uses one worker regardless of the worker limit.
- **Mixed sparse and dense edits.** With eight siblings and batches alternating one and 64 edits, `--bypass-edits 64` sent each dense batch to Stim and resumed cached evaluation on every subsequent sparse batch. It beat eager reuse without bypass on 102 of 108 mixed traces. Against direct Stim, it won 54 of 54 at one worker and only 3 of 54 at four. [Warm-cache comparison](../benchmarks/README.md#dense-bypass-across-all-six-graph-families)
- **Dense edits from the start.** Adding `--defer-cache` to bypass avoided building a cache on every dense-only trace. Direct and deferred elapsed times were within 0.2% on one worker and about 3.4% on four, by geometric mean. When batches of eight sparse variants followed dense ones, deferred reuse beat direct Stim by 1.45× on one worker. With sparse singletons, direct Stim was faster at both worker counts. [Dense-first comparison](../benchmarks/README.md#starting-with-a-dense-batch)

The 64-edit cutoff is an opt-in setting tested on these circuits. The crossover varied with gate count, and all timings came from one CPU. A second machine and intermediate edit densities are the next useful tests before changing the default.

## Correctness and reproduction

Slide figures (SVG, with PNG copies in the same directory) use the rounded
values in the recorded benchmark tables, not new runs:

- [Sibling count](figures/siblings.svg) — [Hamiltonian graph families](../benchmarks/README.md#hamiltonian-graph-families).
- [Edit density](figures/edit-density.svg) — [two 55-qubit circuits](../benchmarks/README.md#when-edits-become-dense).
- [Dense bypass](figures/dense-bypass.svg) — [six-family bypass comparison](../benchmarks/README.md#dense-bypass-across-all-six-graph-families).

The corpus check passed 3,819,562 signed tableau comparisons across 2,264 circuits and 1,907,528 gate slots. For each nonempty circuit it compared the base and every single-slot toggle against fresh Stim compilation, then retained the middle slot and repeated the checks. Multi-edit coverage comes from the generated traces and tests. [Corpus verification method](../benchmarks/README.md#full-hamiltonian-correctness-run)

From the repository root, build the flake and use the pinned CliffordOpt `bravyi_ham.csv`. Run these Bash commands with GNU awk supporting `--csv`. The CPU list selects four physical performance cores on the study machine. Adjust it to the topology of the machine being tested. Timing values can vary with the build and host. [Pinned CliffordOpt dataset](https://github.com/m-webster/CliffordOpt/tree/4663db0d38eb1a8bb40d8e91308a75c5a5a9d40c/examples/QCFiles)

```bash
nix build
data=bravyi_ham.csv
echo "7e4505686f2d2ed3a9c697d2825e33f0e1a225cbc5325db8404b77c66d5ed50c  $data" | sha256sum -c -
./result/bin/qics "$data" --verify-corpus

export OMP_DYNAMIC=false OMP_PLACES=cores OMP_PROC_BIND=close
run_study() { taskset -c 0,2,4,6 bash "benchmarks/$1.sh" ./result/bin/qics "$data"; }
run_study hamiltonian_families > families.csv && gawk --csv -f benchmarks/summarize_families.awk families.csv
run_study family_bypass > bypass.csv && gawk --csv -f benchmarks/summarize_bypass.awk bypass.csv
run_study family_cache_start > start.csv && gawk --csv -f benchmarks/summarize_cache_start.awk start.csv
```
