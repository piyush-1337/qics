#set document(title: "Reusing a Clifford circuit after a gate edit", author: "Piyush Katkar")
#set page(paper: "a4", margin: (x: 25mm, y: 23mm), numbering: "1")
#set text(size: 11.5pt)
#set par(leading: 0.65em)
#set heading(numbering: "1.")

#text(20pt, weight: "bold")[Reusing a Clifford circuit after a gate edit]

Piyush Katkar · CS24B031 \
QICS (Quantum Incremental Circuit Simulation)

= The problem
Suppose an optimizer tries removing four different gates from the same circuit. It needs four answers, but only one candidate becomes the starting point for the next round. Running Stim four times is a useful baseline: it gives exactly the answer we need, but each run processes the unchanged gates again. At the other extreme, updating a cache as if every trial were permanent does work for three candidates that will be discarded.

QICS separates *trying* an edit from *keeping* it. Its result is the Clifford transformation, represented by the signed images of the $X$ and $Z$ generators on each qubit. This is not a measurement sampler. The circuit has fixed gate positions, called slots; removing a gate makes its slot the identity, and restoring it puts the original gate back. Arbitrary gate replacements are outside the experiment.

== What a removal changes
Write the circuit as $U = B G A$, where $A$ runs before gate $G$ and $B$ runs after it. Removing $G$ should give $B A$. Instead of recomputing either part, multiply the old transformation on the left by a correction:

$ (B G^(-1) B^(-1)) U = B G^(-1) B^(-1) B G A = B A. $

For a one-qubit example, apply an $S$ gate followed by an $H$. The signed image of $X$ is $-Y$: $S$ sends $X$ to $Y$, and $H$ sends $Y$ to $-Y$. Remove $S$ and the remaining circuit sends $X$ to $Z$. The correction is the inverse quarter turn about $X$, because the suffix $H$ sends the original rotation axis $Z$ to $X$. It takes the old image $-Y$ to $Z$ without running the circuit again. Dropping the minus sign would give the wrong result.

The implementation stores the axes of these turns rather than a full tableau per gate. One backward pass transports them through their suffixes. Each supported slot needs at most three signed, packed Pauli strings. The input gates are H, S, CX, CZ, X, Z, SWAP and identity. An identity slot takes no turns but still occupies its original position.

#pagebreak()
= What happens between batches
All siblings in a batch start from the same reference. A trial applies its corrections to produce an owned result; it does not change the reference used by the next sibling. Once a toggle is accepted, earlier slots may need new axes because their suffix now includes a changed gate. Later slots have exactly the same suffix as before. The accepted slot’s correction is inverted so that it can be restored.

Updating earlier slots immediately is not always worth the cost. For example, removing the last gate can change the suffix for every earlier slot. If the next batch has only one candidate, it may cost less to leave the cache alone and replay that removal once. With sixteen candidates the same pending edit would be paid for sixteen times. A second toggle at the same position cancels the first.

== Five ways to run the same trace
- *Direct Stim:* compile each candidate from its active gates.
- *Older reference:* leave the initial cache in place and replay accumulated differences.
- *Periodic:* rebuild the reference at a fixed interval (four batches in the main sweep).
- *Maintain after acceptance:* update the affected cached corrections after each accepted change.
- *Adaptive:* before a batch, compare replaying pending edits, maintaining the cache, and rebuilding. The estimate uses the number of generator rows, affected axes and announced siblings. It does not know where the next edit will occur.

== Measurements
The CPU study used an Intel i5-12450HX and circuits from CliffordOpt. Within each of six graph families, three records were selected by file position. Each of the 18 records ran with three seeds, five workload shapes, and one or four workers: 540 traces. Each trace had 16 batches. The first sibling was accepted after each batch. These are real input circuits but generated edits, not logs from a running optimizer.

All five strategies saw the same edits. The timer included initial compilation, evaluation, cache maintenance and copying out the signed generators. Parsing, generating edits and checking results against fresh Stim were outside the timer. Five trials rotated strategy order. Each speedup on the next page is a geometric mean of 54 paired ratios of median elapsed times, not the best run.

Separately, a corpus check covered 2,264 circuits and 1,907,528 gate slots. It checked the base and single-slot toggles against Stim, then retained a middle slot where possible and checked again: 3,819,562 signed comparisons passed. That count is not a count of distinct multi-edit circuits; multi-edit checks came from tests and benchmark traces.

#pagebreak()
= Where reuse pays
#figure(image("figures/report-workloads.svg", width: 100%),
  caption: [Adaptive reuse with dense bypass off. The dotted line marks equal elapsed time.])

Compare the two workloads with two edits per candidate. Going from four to sixteen siblings raises the one-worker speedup from 3.95× to 8.21×. At four workers the advantage is smaller. Direct Stim can compile siblings in parallel too, whereas QICS still prepares and maintains the shared cache serially.

Beating direct compilation does not mean the adaptive decision was the best one. With four siblings, two edits and four workers, adaptive beat direct on every trace. Yet on 33 of the 54 traces it took more than 10% longer than the fastest fixed strategy. The fastest fixed strategy here was chosen *after* measuring the whole trace; the adaptive policy had to decide beforehand.

== How many edits are too many?
A separate one-worker experiment held the batch size at eight and used two 55-qubit circuits. At 32 edits the 481-gate circuit was already faster to rebuild (0.82×). The 2,737-gate circuit still benefited from corrections (1.16×). By 64 edits, direct compilation won on both. Gate count matters: “32 edits” is not a sufficient rule for deciding whether to reuse a cache.

This motivated an optional dense-batch bypass. It sends dense candidates straight to Stim rather than rebuilding the cache and then paying for all their corrections anyway. On traces alternating one and 64 edits, bypassing at 64 beat ordinary eager reuse on 102 of 108 traces. Against direct Stim it won all 54 one-worker traces but only three of the 54 four-worker traces. Bypass improved the policy without making it the fastest choice on every machine configuration.

#pagebreak()
= Starting without a cache
Bypass still leaves a problem if the *first* batch is dense: why build a cache before sending everything to Stim? A follow-up experiment started every trace with eight candidates of 64 edits each. Every second batch either stayed dense or introduced sparse candidates. This time the sample was one record per family and two seeds, giving 12 paired traces per bar.

#figure(image("figures/report-cache-start.svg", width: 100%),
  caption: [Deferred cache construction with dense bypass, by workload in every second batch.])

On the dense-only traces, deferred construction never allocated correction entries. At one worker this brought elapsed time to within 0.2% of direct Stim. A batch of eight sparse candidates justified building the cache on the second batch. A sparse singleton did not: setup waited until batch eight, and even then direct compilation was faster overall.

= Conclusion
The case I would choose for QICS is a batch of many slightly different candidates from one parent. A compact correction is cheap to reuse there, and a discarded candidate leaves no maintenance work behind. I would not choose eager caching just because two circuits have the same topology: in the main sweep direct Stim won every 64-edit trace.

The timings come from one CPU and equal samples of six graph families. The 64-edit threshold was tested explicitly; it is not a learned or portable cutoff. A useful next experiment is to repeat the intermediate edit counts on another CPU before changing the default. There are no GPU or measurement-sampling results in this report.

== Sources and reproduction
- #link("https://github.com/quantumlib/Stim")[Stim], used for direct compilation and signed-tableau checks.
- #link("https://github.com/m-webster/CliffordOpt/tree/4663db0d38eb1a8bb40d8e91308a75c5a5a9d40c/examples/QCFiles")[CliffordOpt circuit data], pinned Hamiltonian CSV.
- QICS repository: `docs/cpu_study.md` gives the dataset checksum, CPU affinity and reproduction commands. `benchmarks/README.md` records the individual experiments, including the fixed-policy comparisons.
