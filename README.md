# QICS — Quantum Incremental Circuit Simulation

CPU-first experiments in reusing compiled Clifford circuit transformations.
See [the project specification](docs/proj_spec.md). The `qics` module
compiles H, S, CX and CZ circuits to signed generator images using Stim.

## Development (x86_64 Linux)

From the repository root, with Nix flakes enabled:

```sh
nix develop
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./build/qics
```

Alternatively, use `direnv allow` to enter the shell automatically.
CMake fetches the checksum-pinned Stim 1.15.0 source on first configuration
and links its C++ library. For offline builds, pass
`-DFETCHCONTENT_SOURCE_DIR_STIM=/absolute/path/to/Stim-1.15.0` to CMake.
The flake pins GCC 16, CMake and the editor tools to the reference project's
nixpkgs revision. Keep CMake's experimental standard-module token in sync
when upgrading CMake. For editor integration, point your language server at
`build/compile_commands.json`.
