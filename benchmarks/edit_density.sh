#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash edit_density.sh qics bravyi_ham.csv" >&2
    exit 2
fi
first=true
for record in cycle_graph_55_n_55_nsteps_36 triangular_lattice_graph_9_n_55_nsteps_12; do
    for seed in 871 1217; do
        for edits in 1 8 32 64; do
            rows=$("$1" "$2" "$record" --batches 12 --variants 8 --edits "$edits" \
                --period 4 --seed "$seed" --profile --csv)
            if $first; then printf '%s\n' "$rows"; first=false
            else printf '%s\n' "${rows#*$'\n'}"; fi
        done
    done
done
