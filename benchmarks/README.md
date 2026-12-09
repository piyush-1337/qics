# CPU reference-policy experiment

The adaptive policy at jj change `lktrtvow` was fixed before this evaluation. Earlier
experiments used CliffordOpt's `rlf_list_1` through `rlf_list_4` with seeds
17, 42 and 2501. The held-out sweep uses four different circuits and three
different seeds. The comparator is the fastest of the four fixed strategies
for **each whole trace**, selected after timing; it is not an online policy.

## Reproduce

Build in Release mode and obtain [the pinned CliffordOpt CSV](https://raw.githubusercontent.com/m-webster/CliffordOpt/4663db0d38eb1a8bb40d8e91308a75c5a5a9d40c/examples/QCFiles/RL_SAT_circuits.csv)
(SHA-256 `5f3110ed9048e94628c2d789c6bcbf0bcbdc575747e59938db2d7df9fa0c4314`).
Run from the project root:

```sh
taskset -c 0 bash benchmarks/held_out.sh build/release/qics RL_SAT_circuits.csv > held-out.csv
```

The script takes an executable and a dataset; omit `taskset` if CPU 0 is
unavailable. It writes 480 rows: five strategies × four circuits × three
seeds × eight workloads. Each workload retains one two-edit candidate after
each of 32 batches. Trace generation and validation are untimed; all
strategies return the complete signed generator images. Use the median for
each strategy within a trace before computing ratios between strategies.

## Initial results

Release build at jj change `zotlstvx`, GCC 16.2, i5-12450HX, pinned to CPU 0.
Each row summarizes 12 traces. Both ratios are geometric means; higher
speedup is better, and a time ratio near one means the adaptive policy
tracked the fastest fixed strategy. These short timings are not confidence
intervals or a claim about other processors.

| Variants/batch | Region | Direct / adaptive | Adaptive / best fixed |
|---|---|---:|---:|
| 1 | all | 1.27× | 1.27 |
| 2 | all | 1.86× | 1.03 |
| 4 | all | 2.13× | 1.00 |
| 8 | all | 2.26× | 1.00 |
| 16 | all | 2.33× | 1.00 |
| 1 then 16, alternating | all | 2.26× | 1.00 |
| 1 then 16, alternating | early | 2.35× | 1.00 |
| 1 then 16, alternating | late | 2.25× | 1.00 |

Across all 96 traces, adaptive was within 5% of the best fixed strategy
or faster on 82, with a worst time ratio of 1.63. Of 3,072 batch decisions,
101 needed no change, 655 replayed, 2,313 maintained and 3 rebuilt. The
weakest workload was sustained one-variant batches. For example, on the
72-gate `rlf_list_7` at seed 101 it kept replaying for all 31 noninitial
batches: adaptive took 1.214 ms versus 0.818 ms for maintained. The model
estimates the next two batches, not the cost of keeping the same pending
edits for many batches. Rebuilds were rare; their speed is not established
by this experiment.

## Signed output cost

We then changed only output formatting: instead of using an output stream
per Pauli string, write its sign and symbols directly into the owned string.
All five strategies still produce the same full result; a dedicated test
compares its bytes against Stim's formatter at widths up to 129 qubits.
Repeating the identical pinned sweep, adaptive time fell by a geometric
mean factor of 2.05, and direct time by 1.35. The adaptive output phase alone
fell by a factor of 3.60. Decision counts were identical. These are sequential
before/after experiments, not paired hardware-counter measurements.

## Persistent edits and confirmation

The revised policy includes announced variants from earlier batches for
which a still-pending slot was replayed. Slots toggled back to their
reference state lose their credit. This is a rent-versus-update heuristic,
not a fit to the outcome of individual traces.

To check the revision, run the same script with a third argument
`confirmation`. This selects four previously unused SAT synthesis records
and seeds 337, 2027 and 4099. Both versions used the faster signed formatter.
Across these 96 new traces:

- Adaptive was 3.14× faster than direct (geometric mean), and its time was
  1.007× the best fixed time. It was within 5% of best or faster on 89/96;
  its worst time ratio was 1.124.
- At one variant per batch, adaptive time improved by a factor of 1.27 over
  the previous policy on the same 12 traces. Alternating workloads were
  essentially unchanged (time ratio 1.000).
- The revised policy maintained on 2,473 batches, replayed on 499 and
  needed no changes on 100. No rebuilds were selected on this split.
  Dense edits and larger circuits remain separate workloads.

## Known editable slots on long circuits

On the pinned `bravyi_ham.csv` (SHA-256
`7e4505686f2d2ed3a9c697d2825e33f0e1a225cbc5325db8404b77c66d5ed50c`),
we declared eight editable slots before generating each trace. For each
record we ran the CLI twice, changing only `--cache-selected`. Both runs
included full signed output and checked variants against direct Stim. All
other gates remained part of the reference circuit.

| Record (55 qubits each) | Gates | All-slot adaptive | Selected-slot adaptive |
|---|---:|---:|---:|
| cycle_graph_55_n_55_nsteps_36 | 481 | 4.038 ms | 3.272 ms |
| triangular_lattice_graph_9_n_55_nsteps_12 | 2,737 | 5.960 ms | 3.659 ms |

Values are the median of the three per-seed end-to-end medians (seeds 101,
337 and 2027). Use `--batches 16 --variants 8 --edits 2 --profile`, pinned
to CPU 0. The respective `--slots` arguments were
`0,68,137,206,274,343,411,480` and `0,391,782,1173,1564,1955,2346,2736`.
At 2,737 gates the median profiled maintenance phase fell from 1.242 ms
to 0.131 ms. This is a benefit of knowing the editable set in advance, not
a claim that any arbitrary gate can still be edited with this smaller cache.

## Cold starts

On the 481- and 2,737-gate records above, one cold variant favored direct
Stim, while four variants in the first batch favored eager adaptive reuse.
We therefore tested (not fitted on the evaluation records) a four-request
threshold. It uses only past direct variants and the current announced
batch. No remaining trace length is available to the policy.

Reproduce the held-out comparison with
`taskset -c 0 bash benchmarks/cold_start.sh build/clean/qics bravyi_ham.csv`.
Three different Hamiltonian records, two new seeds and nine batch shapes
give 54 paired comparisons. Each pair reuses the exact trace and reverses
execution order on the second seed. The table gives geometric mean eager
time divided by deferred time; above one favors deferral.

| Batches | 1 variant/batch | 2 variants/batch | 4 variants/batch |
|---:|---:|---:|---:|
| 1 | 2.52 | 1.33 | 1.00 |
| 3 | 0.90 | 0.68 | 0.99 |
| 6 | 0.64 | 0.76 | 0.95 |

Deferral won all six one-batch comparisons at each of sizes one and two.
For a six-batch stream of singletons it paid for three direct compilations
and then built the cache anyway. At four variants both modes build on the
first batch; their differences illustrate timing noise. The sweep shared
the machine with corpus verification, so treat the ratios as exploratory.
The result supports offering deferral for short sessions, not changing the
default for sustained experimentation.

## Full Hamiltonian correctness run

The pinned Hamiltonian CSV above passed verification across **2,264
circuits, 1,907,528 gate slots and 3,819,562 signed tableau comparisons**.
Each nonempty record was checked before and after retaining its middle
slot, comparing the base and every single-slot toggle against fresh Stim
compilation in each round. Empty records were checked once. This covers
all single-slot variants at those two references, not all edit subsets.

Reproduce with `qics bravyi_ham.csv --verify-corpus --progress`. The run
used six concurrent workers on disjoint inclusive ranges of 24 records
(shorter final range). The progress logs contained each index from 1 to
2,264 exactly once. The sum of worker totals matched an independent count
from the source CSV. These parallel checks are not performance timings.

## When edits become dense

Run `taskset -c 0 bash benchmarks/edit_density.sh build/clean/qics bravyi_ham.csv`
to compare the unchanged eager policy and four fixed baselines on two
55-qubit records. Each trace has 12 batches of eight variants, with all
slots eligible, seeds 871 and 1217, and periodic rebuilding every four
batches. The table reports geometric mean direct time / adaptive time
over the two seeds. Above one favors adaptive reuse.

| Gate count | 1 edit | 8 edits | 32 edits | 64 edits |
|---:|---:|---:|---:|---:|
| 481 | 6.78× | 2.41× | 0.82× | 0.55× |
| 2,737 | 7.37× | 1.83× | 1.16× | 0.79× |

On the 481-gate circuit with 64 edits, adaptive rebuilt before all 22
noninitial batches across both seeds and still lost to fresh Stim. On the
longer circuit with 64 edits, it rebuilt 10 times and replayed 12 times;
direct Stim won there too. A rebuild refreshes the reference, but every
candidate still needs 64 corrections. A possible next policy action is to
compile dense candidates directly even with a warm cache. These two records
are evidence for testing that action, not for a universal edit cutoff.

## Bypassing a warm cache

Run `taskset -c 0 bash benchmarks/warm_bypass.sh build/clean/qics bravyi_ham.csv`.
The 64-edit threshold was chosen from the density experiment above and
tested on three different records with two new seeds. Each pair replays the
same 12 batches of eight variants, with and without `--bypass-edits 64`.
Eager cache construction and retaining accepted edits are charged in both
runs. Execution order reverses on the second seed.

| Edits per variant | Bypassed batches (of 72) | Adaptive without / with bypass | Direct / adaptive with bypass |
|---|---:|---:|---:|
| 1 | 0 | 0.99× | 5.94× |
| 64 | 72 | 2.05× | 0.95× |
| Alternating 1 and 64 | 36 | 1.50× | 1.32× |

Ratios are geometric means over six traces per row; higher favors bypass.
Bypass beat ordinary adaptive reuse on every dense and mixed trace.
For uniformly dense edits direct Stim still won on geometric mean because
it never built or tracked a cache. The mixed workload is the stronger reason
to keep a warm cache: dense batches use Stim and the next sparse batch can
reuse the retained circuit. The threshold remains opt-in.

## Estimating the bypass threshold

`--auto-bypass` uses `ceil(22 + 0.42 × gates / qubits)`. Linear
interpolation of the original density sweep's average adaptive-minus-direct
times puts the crossings near 26 and 43 edits for its two 55-qubit circuits.
The rounded coefficients approximate those points. The inverse dependence
on width is a hypothesis (corrections touch two generator rows per qubit),
not a width effect established by that calibration.

Reproduce with `taskset -c 0 bash benchmarks/auto_bypass.sh build/clean/qics bravyi_ham.csv`.
Three previously unused records (15, 54 and 64 qubits) and two new seeds
give six matched traces per row. Batches alternate one edit and the listed
count. Each trace was run with bypass off, with the fixed 64-edit cutoff,
and with the estimated cutoff (26, 31 and 33 respectively).

| Alternate edits | Off / estimated time | Fixed / estimated time |
|---:|---:|---:|
| 16 | 1.00 | 1.00 |
| 32 | 0.97 | 0.96 |
| 48 | 1.07 | 1.08 |
| 64 | 1.30 | 1.00 |

Ratios are geometric means; above one favors the estimate. Across the
24 traces it beat bypass-off by 7.5% in speedup terms but barely differed
from fixed-64 (1.01×). At 32 edits it sometimes switched too soon. The
results do not support replacing the default or claiming a general cutoff.

## Deferring setup across dense batches

Build the previous implementation at `5923190a` and the revised implementation
in Release mode. Run `taskset -c 0 bash benchmarks/deferred_bypass.sh previous-qics current-qics bravyi_ham.csv`.
Both binaries use the same 64-edit threshold and enable deferred setup. Each row
summarizes three CliffordOpt records with two seeds on the i5-12450HX.

| Batches | Variants per batch | Edits per variant | Previous / revised adaptive median (geometric mean) |
|---:|---|---|---:|
| 1 | 8 | 64 | 1.37× |
| 10 | alternating 4 and 1 | 64 | 1.13× |
| 10 | alternating 4 and 1 | alternating 64 and 1 | 1.29× |
| 10 | alternating 4 and 1 | 1 | 1.00× |

The revised policy built no cache on the dense-only traces. On the mixed
traces it built the cache on batch eight when the fourth sparse candidate
arrived. It then used the warm cache again on batch ten.

## Signed generator output

Stim stores X and Z bits separately. The output conversion reads a byte
from each plane and decodes eight Pauli characters using two four-character
lookups. A scalar loop handles the final partial byte.

These measurements compare the scalar build at `edf6a796` with byte decoding
on the same CPU. Pin each executable to CPU 0 and use the same CSV with
`--batches 16 --variants 16 --profile --csv`. Seeds were 283, 1201, 5107,
and 7013, with executable order reversed for the second and fourth seeds.
Ratios are geometric means of paired scalar / byte-decoding times.

| Record | Adaptive output phase | Adaptive end to end |
|---|---:|---:|
| cycle_graph_15_n_15_nsteps_19 | 1.52× | 1.22× |
| cycle_graph_35_n_35_nsteps_27 | 2.50× | 1.56× |
| square_grid_graph_8_n_64_nsteps_19 | 4.06× | 1.77× |

Both builds return owned strings for every X and Z generator. Output times
come from the separate profiling replay, and end-to-end times are medians
of five uninstrumented runs per trace.

## CPU workers

On the i5-12450HX, CPUs 0, 2, 4 and 6 are separate performance cores.
The following command compares one, two and four workers at identical
seeds and retains one two-edit variant after each batch.

```sh
OMP_DYNAMIC=false OMP_PLACES=cores OMP_PROC_BIND=close taskset -c 0,2,4,6 \
  bash benchmarks/cpu_workers.sh build/clean/qics bravyi_ham.csv > cpu-workers.csv
```

| Variants per batch | Direct, 2 workers | Direct, 4 workers | Adaptive, 2 workers | Adaptive, 4 workers |
|---:|---:|---:|---:|---:|
| 1 | 1.00× | 0.99× | 1.00× | 0.99× |
| 4 | 1.87× | 3.48× | 1.19× | 1.32× |
| 16 | 1.95× | 3.53× | 1.39× | 1.71× |
| 64 | 1.96× | 3.82× | 1.61× | 2.56× |

Each cell is the geometric mean of six paired single-worker / multi-worker
medians. Single-variant batches use the serial path at every worker setting.
Setup and cache maintenance are serial. The sweep ran at `2359d1e8` after
the package build and corpus check had finished.

We also tried charging the replay heuristic for the longest worker slice
of the batch, `ceil(variants / workers)`, including accumulated replay
credit. We tested the three records from the deferred-bypass study with
two and four workers, seeds 619 and 1709, 24 batches and rebuild period 4.
Batch sizes and edit counts were 4 with one edit, 16 with two, alternating
4 and 32 with four, and alternating 32 and 4 with eight. The candidate
won 7 of 48 paired traces. The geometric mean original / candidate time
was 0.973×. QICS continues to charge replay by variant count.

## Hamiltonian graph families

We sampled all six graph families in the pinned Hamiltonian CSV. Within each
family, in file order, we selected the records at zero-based indices
`floor((n - 1) * q / 4)` for q equal to 1, 2 and 3. Each of the 18 records
ran with three new seeds, five workloads and two worker limits. This gives
540 traces and 2,700 strategy medians. Each trace includes 16 batches and
uses the default eager policy, all gate slots, and periodic rebuilds every
four batches. The dense workload also uses the default bypass-off setting.

```sh
OMP_DYNAMIC=false OMP_PLACES=cores OMP_PROC_BIND=close taskset -c 0,2,4,6 \
  bash benchmarks/hamiltonian_families.sh build/clean/qics bravyi_ham.csv > families.csv
gawk --csv -f benchmarks/summarize_families.awk families.csv
```

Each speedup is the geometric mean of 54 paired direct / adaptive median
times on the i5-12450HX. The last two columns count traces where adaptive
took at most 110% of the fastest fixed strategy's time. The fixed strategy
is selected separately for each whole trace after measuring all four.

| Variants per batch | Edits | Speedup, 1 worker | Speedup, 4 workers | Within 10%, 1 worker | Within 10%, 4 workers |
|---|---:|---:|---:|---:|---:|
| 1 | 1 | 2.76× | 2.77× | 50/54 | 50/54 |
| 4 | 2 | 3.95× | 1.52× | 36/54 | 21/54 |
| 16 | 2 | 8.21× | 3.94× | 54/54 | 53/54 |
| Alternating 4 and 32 | 8 | 3.07× | 1.45× | 54/54 | 29/54 |
| 8 | 64 | 0.55× | 0.34× | 0/54 | 0/54 |

Adaptive beat direct Stim on every trace with one, two or eight edits.
Direct Stim won all 108 dense traces. At four workers and four variants
the fastest fixed strategy also beat adaptive by more than 10% on 33 of
54 traces. These measurements cover equal samples from six families on
one machine. A production workload could weight those families differently.

## Storage of retained corrections

The cache now appends all Pauli axes into one vector during the suffix
sweep. Two consecutive offsets bound each editable slot's correction.
Accepting a slot visits the contiguous range belonging to earlier slots.

We compared the previous per-slot vectors at `2359d1e8` with the contiguous
layout on the two 55-qubit records and the eight-slot selections listed in
the selected-slot experiment above. Both modes evaluated the same eight
editable locations. In the full-cache runs every circuit slot had a stored
correction. Each run used 16 batches of eight two-edit variants on CPU 0.
Seeds were 101, 337, 2027 and 7933, with executable order reversed on the
second and fourth seeds.

| Gates | Cached slots | Axes | Previous bytes | Contiguous bytes | Adaptive setup speedup | Adaptive end-to-end speedup |
|---:|---:|---:|---:|---:|---:|---:|
| 481 | 481 | 1,328 | 106,528 | 91,184 | 1.16× | 1.02× |
| 481 | 8 | 22 | 4,072 | 3,880 | 1.00× | 0.99× |
| 2,737 | 2,737 | 6,623 | 547,936 | 448,112 | 1.22× | 1.06× |
| 2,737 | 8 | 19 | 3,928 | 3,688 | 0.99× | 1.00× |

Bytes cover the retained reference as reported by `--profile`. Setup
speedups use the separate profiling replays. End-to-end speedups use the
five-trial medians. Both ratios are geometric means across seeds. The
larger full cache saved 99,824 bytes. The eight-slot caches were already
small, and their end-to-end times varied by about 1%.
The contiguous layout passed the full 2,264-record corpus check, including
3,819,562 signed comparisons before and after retaining the middle slot.

## Dense bypass across all six graph families

At `161d9c7a` we repeated the 18-record family sample with seeds 733,
2357 and 3571. Each pair replayed the same 16 batches of eight variants
with eager cache setup. One run enabled `--bypass-edits 64`. The other used
the default policy. Execution order was balanced across records at each
worker count. All candidates went through the signed Stim verification pass
before timing.

```sh
OMP_DYNAMIC=false OMP_PLACES=cores OMP_PROC_BIND=close taskset -c 0,2,4,6 \
  bash benchmarks/family_bypass.sh build/clean/qics bravyi_ham.csv > family-bypass.csv
gawk --csv -f benchmarks/summarize_bypass.awk family-bypass.csv
```

Each row summarizes 54 matched pairs on the i5-12450HX. Ratios are
geometric means of per-trace medians. Values above one favor bypass.

| Edits per variant | Workers | Bypass off / on | Direct Stim / bypass on | Faster than bypass off | Faster than direct Stim |
|---|---:|---:|---:|---:|---:|
| Alternating 1 and 64 | 1 | 1.33× | 1.46× | 52/54 | 54/54 |
| Alternating 1 and 64 | 4 | 1.23× | 0.87× | 50/54 | 3/54 |
| 64 throughout | 1 | 1.69× | 0.97× | 54/54 | 0/54 |
| 64 throughout | 4 | 2.24× | 0.82× | 54/54 | 0/54 |

Every mixed trace with bypass enabled recorded eight bypasses and eight
cache preparation decisions. Each began with a sparse batch and resumed
cached evaluation seven times after a dense batch. Every dense-only trace
bypassed all 16 batches and still paid for the initial cache and retaining
edits. Direct Stim was fastest of these two choices on every dense-only
trace. For the mixed workload, retaining the cache paid off against direct
Stim on one worker and on only three of the 54 four-worker traces.

## Starting with a dense batch

With the same 64-edit bypass threshold, we tested eager and deferred cache
construction on the middle sampled record from each of the six families.
All traces started with eight 64-edit variants. Every second batch either
repeated that workload or supplied one or eight single-edit variants.
Each pair used the same 16 batches and worker limit. The order of the two
policies reversed between seeds 733 and 2357.

```sh
OMP_DYNAMIC=false OMP_PLACES=cores OMP_PROC_BIND=close taskset -c 0,2,4,6 \
  bash benchmarks/family_cache_start.sh build/clean/qics bravyi_ham.csv > cache-start.csv
gawk --csv -f benchmarks/summarize_cache_start.awk cache-start.csv
```

Each row reports geometric means of paired median elapsed times across
12 traces on the i5-12450HX. Values above one favor deferred setup.

| Every second batch | Workers | Eager / deferred | Direct Stim / deferred |
|---|---:|---:|---:|
| Eight dense variants | 1 | 1.028× | 0.998× |
| Eight dense variants | 4 | 1.100× | 0.967× |
| Eight sparse variants | 1 | 1.026× | 1.452× |
| Eight sparse variants | 4 | 1.045× | 0.866× |
| One sparse variant | 1 | 1.069× | 0.924× |
| One sparse variant | 4 | 1.117× | 0.779× |

Every dense-only deferred trace finished with zero cached slots and zero
setup time. A sparse batch of eight triggered construction on batch two.
With sparse singletons, the fourth eligible variant arrived on batch eight.
The profiles matched the expected number of cache preparations and warm
bypasses in all 72 pairs. Deferral beat eager setup in 68 pairs. Its
strongest advantage over direct Stim occurred with eight sparse variants
and one worker. With four workers, direct Stim had the lower geometric
mean time in all three workloads.
