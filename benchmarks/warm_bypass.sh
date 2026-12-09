#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash warm_bypass.sh qics bravyi_ham.csv" >&2
    exit 2
fi
first=true
for record in cycle_graph_35_n_35_nsteps_27 path_graph_25_n_25_nsteps_32 triangular_lattice_graph_6_n_28_nsteps_16; do
    for seed in 421 1877; do
        for workload in 1:1 64:64 1:64; do
            IFS=: read -r edits alternate <<< "$workload"
            modes=(cached bypass)
            if [[ $seed == 1877 ]]; then modes=(bypass cached); fi
            for mode in "${modes[@]}"; do
                flags=()
                if [[ $mode == bypass ]]; then flags+=(--bypass-edits 64); fi
                rows=$("$1" "$2" "$record" --batches 12 --variants 8 --edits "$edits" \
                    --alternate-edits "$alternate" --period 4 --seed "$seed" --profile --csv "${flags[@]}")
                if $first; then printf '%s\n' "$rows"; first=false
                else printf '%s\n' "${rows#*$'\n'}"; fi
            done
        done
    done
done
