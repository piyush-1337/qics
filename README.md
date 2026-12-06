# QICS — Quantum Incremental Circuit Simulation

CPU-first experiments in reusing compiled Clifford circuit transformations.
See [the project specification](docs/proj_spec.md). The `qics` module
compiles H, S, CX and CZ circuits to signed generator images using Stim.

## Gate edits

Each gate occurrence has a stable, zero-based slot. Construct an
`edit_cache` from a circuit; `evaluate(slots)` returns all signed X and Z
images for that variant without changing the reference. Slots can arrive in
any order and toggling a slot twice cancels. `retain(slot)` makes one
toggle permanent so subsequent evaluations start from the new reference.

For a gate followed by suffix B, the output-side deletion is B G⁻¹ B⁻¹.
The cache builds these corrections in a backward sweep. A positive axis P
denotes exp(−iπP/4); negating the axis reverses the turn. S uses Z; H uses
Z, X, Z. CX and CZ use the control Z, the target X or Z, and the negated
product of those commuting axes. Each axis is transported through B, so a
slot stores at most three signed packed Pauli strings, not a whole tableau.
After retaining a toggle, only earlier slots need their axes conjugated;
the retained correction is inverted and later slots stay untouched.

## Development (x86_64 Linux)

From the repository root, with Nix flakes enabled:

```sh
nix develop
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/qics RL_SAT_circuits.csv rlf_list_1
```

Alternatively, use `direnv allow` to enter the shell automatically.
Supply a [CliffordOpt CSV](https://github.com/m-webster/CliffordOpt/tree/4663db0d38eb1a8bb40d8e91308a75c5a5a9d40c/examples/QCFiles)
and record name, or pass a single OpenQASM file in the same H/S/CX/CZ subset.
The executable reads the input directly. It checks cached variants against
Stim before timing direct, frozen-reference, periodic and maintained-cache runs.
CMake fetches the checksum-pinned Stim 1.15.0 source on first configuration
and links its C++ library. For offline builds, pass
`-DFETCHCONTENT_SOURCE_DIR_STIM=/absolute/path/to/Stim-1.15.0` to CMake.
The flake pins GCC 16, CMake and the editor tools to the reference project's
nixpkgs revision. Keep CMake's experimental standard-module token in sync
when upgrading CMake. For editor integration, point your language server at
`build/compile_commands.json`.
