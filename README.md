# QICS — Quantum Incremental Circuit Simulation

CPU-first experiments in reusing compiled Clifford circuit transformations.
See [the project specification](docs/proj_spec.md). The `qics` module
compiles H, S, CX and CZ circuits to signed generator images using Stim.
It also accepts X, Z, SWAP and identity slots used in the CliffordOpt data.

The [CPU study](docs/cpu_study.md) reports when reuse beats direct Stim,
how that changes with worker count, and how to reproduce the comparisons.

## Gate edits

Each gate occurrence has a stable, zero-based slot. Use
`edit_cache::create(circuit)`; `evaluate(slots)` returns all signed X and Z
images for that variant without changing the reference. Slots can arrive in
any order and toggling a slot twice cancels. `retain(slot)` makes one
toggle permanent so subsequent evaluations start from the new reference.

If the experiment knows its editable slots in advance, pass them as the
second argument to `edit_cache::create` or `adaptive_cache::create`.
The cache owns a normalized copy of the selection. Unselected gates still
contribute to the transformation and suffixes, but have no correction
entry. Attempting to toggle one returns an error. Omitting the selection
caches all slots; an explicitly empty span caches none.

For a gate followed by suffix B, the output-side deletion is B G⁻¹ B⁻¹.
The cache builds these corrections in a backward sweep. A positive axis P
denotes exp(−iπP/4); negating the axis reverses the turn. S uses Z; H uses
Z, X, Z. CX and CZ use the control Z, the target X or Z, and the negated
product of those commuting axes. Each axis is transported through B, so a
slot stores at most three signed packed Pauli strings, not a whole tableau.
After retaining a toggle, only earlier slots need their axes conjugated;
the retained correction is inverted and later slots stay untouched.
X and Z each use two turns about their own axis. SWAP uses three commuting
turns about XX, YY and ZZ. Identity uses none. Removing SWAP or identity
still toggles one original slot; the importer does not expand or drop gates.

For changing batch sizes use `adaptive_cache::create(circuit)`. Call
`prepare(variants)` before a batch, `evaluate(slots)` for each candidate,
and `retain(slots)` for the accepted one. Retained toggles cancel in pairs.
Preparation can keep the pending edits for replay, update the existing
cache in place, or rebuild it from the current circuit. Evaluation remains
exact even if preparation is skipped.

The initial CPU policy estimates work in Pauli-axis comparisons. Applying
a pending slot costs its number of turns times the 2n generator rows;
maintaining it also visits the axes of earlier slots. Replay counts two
batches of the announced size plus earlier announced variants during which
that same slot remained pending. This keeps a persistent edit from being
replayed indefinitely in a stream of small batches. Toggling it back drops
its accumulated cost. Rebuilding uses the
heuristic score 128 × gate count + 2n². These are work estimates, not
measured times. No future edit locations or benchmark timings are used.
See the [held-out CPU experiment](benchmarks/README.md) for reproduction
commands, measured speedups and cases where this heuristic loses.

## Development (x86_64 Linux)

From the repository root, with Nix flakes enabled:

```sh
nix build
./result/bin/qics --help
```

The package builds and tests the release executable with network access
disabled during CMake configuration. Both Nix and standalone CMake use
the archive hashes in `dependencies.json`. For interactive development:

```sh
nix develop
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/qics RL_SAT_circuits.csv rlf_list_1
./build/qics bravyi_Sp_6.csv --verify-corpus
```

Alternatively, use `direnv allow` to enter the shell automatically.
Supply a [CliffordOpt CSV](https://github.com/m-webster/CliffordOpt/tree/4663db0d38eb1a8bb40d8e91308a75c5a5a9d40c/examples/QCFiles)
and record name, or pass a single OpenQASM file using the supported gates.
The executable reads the input directly. It checks cached variants against
Stim before timing direct, frozen-reference, periodic, maintained and adaptive runs.
`--verify-corpus` instead scans the CSV once and checks every record. It
compares every single-slot variant before and after accepting the middle
slot, including restoration of that slot. Empty circuits are checked once;
errors report the record and, for a mismatch, the round and slot. This is
an exhaustive single-slot check, not an exhaustive check of all subsets.
Use `--progress` to log each successfully verified record to stderr.
After an interruption, resume at the next 1-based data record with
`--first-record N`; optionally set an inclusive `--last-record M` for a
shard. Counts are for this invocation only. Resume against the identical CSV.

For performance measurements configure with `-DCMAKE_BUILD_TYPE=Release`.
For example:

```sh
./build/qics RL_SAT_circuits.csv rlf_list_1 --batches 16 --variants 8 --edits 2 --region late --period 4 --seed 17
```

Each variant toggles distinct slots from the current reference. Each batch
retains its first variant. The early and late regions use the first and last
half of the slots (including the middle slot for odd lengths). All five
strategies replay one generated trace. Times are medians of five end-to-end
runs: initial setup, updates and full signed output generation are included;
file I/O, trace generation and Stim cross-checks are excluded.
Use `--alternate-variants N` for a different batch size every second batch.
For an unknown session length, `--defer-cache` benchmarks an alternative
adaptive startup: use direct Stim until prior direct variants plus the
announced batch reach four, then compile the current retained circuit.
The other strategies are unchanged. Eager startup remains the default:
deferral helps isolated requests but can lose on repeated small batches.
Independently, `--bypass-edits N` sends a warm adaptive batch directly
to Stim when each variant toggles at least N slots. The cache still records
the accepted edit; preparation resumes at the next non-bypassed batch.
Use `--alternate-edits M` to change density every second batch. The default
does not bypass. Benchmarks include initial cache construction even when
every subsequent evaluation bypasses it (unless cold deferral is requested).
With both policies enabled, dense batches run directly while the cache is
cold. Only variants below the bypass threshold count toward the four needed
to start the cache. The first cache uses the latest retained circuit.
The profile counts a bypass only when a cache already exists.
Use `--auto-bypass` instead of `--bypass-edits N` to try the experimental
circuit-size estimate. It chooses one threshold per circuit and reports
it in the output; it does not use future batches or timing probes.
Use `--slots 0,7,15` to restrict the trace to those slots. Compare with and
without `--cache-selected` using the same seed: the flag changes cache
construction and maintenance, not which variants are evaluated.
One warm-up/verification pass precedes the timed runs. Strategy order rotates
over five trials so every strategy occupies each timing position once.
`--csv` writes one row per strategy; add `--profile` for phase times and
adaptive decision counts.

`--workers N` evaluates independent siblings on up to N CPU workers with
OpenMP. The default is one. All strategies use the same limit. Cache
preparation and retaining the accepted variant run between batches on the
calling thread. Direct simulation and verification give each worker its own
editable circuit. Parallel profiles report total elapsed batch time in
`batch_wall_ms`. The `evaluate_ms` and `output_ms` columns sum times across
workers and can exceed elapsed time. Wall-clock medians include dispatch,
synchronization, and worker circuit copies. The verification pass warms the
OpenMP runtime before timing starts.

The profiling replay also reports the size of the retained reference cache
after the final batch. `cache_tableau_bytes` and `cache_axis_bytes` count
the padded Stim bit buffers. `cache_structure_bytes` covers the cache
objects and reserved container storage, including the selected-slot index.
`cache_bytes` sums these three values. The scope excludes allocator bookkeeping,
adaptive policy state, temporary tableaus and output strings. A direct run or
a deferred run that finishes without building a cache reports zero.

Add `--profile` to replay each strategy once more with phase timers. Setup
is initial cache construction; evaluation is variant processing excluding
output; output is conversion to owned signed generator strings; maintenance
covers accepting variants, including periodic rebuilds. The phase times
come from a separate run and need not sum to the five-run median.

**Initial CPU comparison.** Release build, i5-12450HX, 32 batches,
two edits, all slots, rebuild period 8, seed 2501. Times are milliseconds:

| CliffordOpt record | Variants/batch | Direct | Frozen | Periodic | Maintained |
|---|---:|---:|---:|---:|---:|
| rlf_list_1 | 1 | 0.217 | 0.137 | 0.194 | 0.190 |
| rlf_list_1 | 4 | 1.540 | 0.431 | 0.405 | 0.334 |
| rlf_list_1 | 16 | 3.161 | 1.629 | 1.492 | 1.147 |
| rlf_list_3 | 1 | 0.357 | 0.189 | 0.218 | 0.186 |
| rlf_list_3 | 4 | 1.236 | 0.693 | 0.670 | 0.543 |
| rlf_list_3 | 16 | 5.308 | 2.654 | 2.522 | 1.994 |

These small circuits illustrate the tradeoff, not a general switching
threshold. At one variant per batch the first circuit favored the frozen
reference, while the second showed little separation between frozen and
maintained. Maintaining the cache was fastest on both at 4 and 16 variants.

A follow-up sweep used records `rlf_list_1` through `rlf_list_4`, seeds
17, 42 and 2501, and the same settings except for batch size. At one
variant per batch, frozen was fastest on 9 of 12 traces and maintained on
3. At 16 variants, maintained was fastest on all 12. On `rlf_list_4`,
seed 42, 16 variants, the maintained profile spent 3.691 ms producing
output versus 0.984 ms evaluating edits, 0.096 ms maintaining the cache
and 0.022 ms setting it up. These figures apply to the current full-string
output contract, not a packed-tableau consumer.
