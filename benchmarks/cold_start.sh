#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash cold_start.sh qics bravyi_ham.csv" >&2
    exit 2
fi
first=true
for record in cycle_graph_35_n_35_nsteps_27 path_graph_25_n_25_nsteps_32 triangular_lattice_graph_6_n_28_nsteps_16; do
    for seed in 419 1291; do
        for batches in 1 3 6; do
            for variants in 1 2 4; do
                modes=(eager deferred)
                if [[ $seed == 1291 ]]; then modes=(deferred eager); fi
                for mode in "${modes[@]}"; do
                    extra=()
                    if [[ $mode == deferred ]]; then extra+=(--defer-cache); fi
                    rows=$("$1" "$2" "$record" --batches "$batches" --variants "$variants" --edits 2 \
                        --seed "$seed" --csv "${extra[@]}")
                    if $first; then printf '%s\n' "$rows"; first=false
                    else printf '%s\n' "${rows#*$'\n'}"; fi
                done
            done
        done
    done
done
