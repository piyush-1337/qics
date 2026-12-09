#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash cpu_workers.sh qics bravyi_ham.csv" >&2
    exit 2
fi
first=true
for record in cycle_graph_15_n_15_nsteps_19 heavy_hexagon_2_n_54_nsteps_19 square_grid_graph_8_n_64_nsteps_19; do
    for seed in 397 2011; do
        counts=(1 2 4)
        if [[ $seed == 2011 ]]; then counts=(4 2 1); fi
        for variants in 1 4 16 64; do
            for workers in "${counts[@]}"; do
                rows=$("$1" "$2" "$record" --batches 16 --variants "$variants" \
                    --edits 2 --period 4 --workers "$workers" --seed "$seed" --profile --csv)
                if $first; then printf '%s\n' "$rows"; first=false
                else printf '%s\n' "${rows#*$'\n'}"; fi
            done
        done
    done
done
