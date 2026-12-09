#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash auto_bypass.sh qics bravyi_ham.csv" >&2
    exit 2
fi
first=true
for record in cycle_graph_15_n_15_nsteps_19 heavy_hexagon_2_n_54_nsteps_19 square_grid_graph_8_n_64_nsteps_19; do
    for seed in 577 1831; do
        for edits in 16 32 48 64; do
            modes=(off auto fixed)
            if [[ $seed == 1831 ]]; then modes=(fixed auto off); fi
            for mode in "${modes[@]}"; do
                flags=()
                case $mode in
                    auto) flags=(--auto-bypass);;
                    fixed) flags=(--bypass-edits 64);;
                esac
                rows=$("$1" "$2" "$record" --batches 12 --variants 8 --edits 1 --alternate-edits "$edits" \
                    --period 4 --seed "$seed" --profile --csv "${flags[@]}")
                if $first; then printf '%s\n' "$rows"; first=false
                else printf '%s\n' "${rows#*$'\n'}"; fi
            done
        done
    done
done
