# Reusing compiled simulation across changing quantum circuits

1. Huang. qTask. Task-parallel Quantum Circuit Simulation with Incrementality. IPDPS 2023. https://tsung-wei-huang.github.io/papers/ipdps23.pdf
2. Dangwal et al. TUSQ. Tracking, Uncomputation, and Sampling for Noisy Quantum Simulation. ISCA 2026. https://doi.org/10.1109/ISCA66397.2026.00163
3. Jiang et al. BQSim. GPU-accelerated Batch Quantum Circuit Simulation using Decision Diagram. ASPLOS 2025. https://tsung-wei-huang.github.io/papers/2025-asplos.pdf

Build a reuse layer around Stim for experiments that repeatedly change a few gates in a quantum circuit. Start with Clifford circuits formed from H, S, CX, and CZ gates.
Use Stim to compute the initial circuit’s transformation, then cache compact corrections describing how gate edits change that transformation.
Apply these corrections to evaluate nearby circuit versions.
When one version becomes the starting point for further changes, update the affected corrections and retain the others.
The layer should choose whether to maintain the current cache, keep an older compiled reference with a list of subsequent edits, or recompile the circuit.

Use Stim at https://github.com/quantumlib/Stim for the initial calculations and correctness checks, and implement the correction and cache management logic in C++.
Obtain circuits from https://github.com/m-webster/CliffordOpt/tree/main/examples/QCFiles.
Generate batches of variants by removing and restoring selected gates, then retain a change before generating the next batch. Check each cached result against direct simulation in Stim, including the signs in the circuit transformation.
Compare full simulation, reuse of an older reference, periodic recompilation, and the proposed cache.
Measure total time, including compilation, cache maintenance, and output copies.
Begin on a regular CPU computer. Larger batches can use CUDA on an NVIDIA GPU, with data transfers included in the measurements. (I can try to get access to an NVIDIA machine if it progresses to that point)
