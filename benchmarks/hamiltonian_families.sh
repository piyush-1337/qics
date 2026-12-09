#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash hamiltonian_families.sh qics bravyi_ham.csv" >&2
    exit 2
fi
records=(
    cycle_graph_35_n_35_nsteps_18 cycle_graph_45_n_45_nsteps_36 cycle_graph_55_n_55_nsteps_26
    heavy_hexagon_2_n_54_nsteps_117 heavy_hexagon_2_n_54_nsteps_39 heavy_hexagon_2_n_54_nsteps_69
    hexagonal_lattice_graph_3_n_54_nsteps_105 hexagonal_lattice_graph_3_n_54_nsteps_30 hexagonal_lattice_graph_3_n_54_nsteps_64
    path_graph_35_n_35_nsteps_17 path_graph_45_n_45_nsteps_36 path_graph_55_n_55_nsteps_25
    square_grid_graph_7_n_49_nsteps_12 square_grid_graph_8_n_64_nsteps_167 square_grid_graph_8_n_64_nsteps_246
    triangular_lattice_graph_6_n_28_nsteps_151 triangular_lattice_graph_6_n_28_nsteps_83 triangular_lattice_graph_8_n_45_nsteps_230
)
first=true
for record in "${records[@]}"; do
    for seed in 733 2357 3571; do
        counts=(1 4)
        if [[ $seed == 2357 ]]; then counts=(4 1); fi
        for shape in 1:1:1 4:4:2 16:16:2 4:32:8 8:8:64; do
            IFS=: read -r variants alternate edits <<< "$shape"
            for workers in "${counts[@]}"; do
                rows=$("$1" "$2" "$record" --batches 16 --variants "$variants" --alternate-variants "$alternate" \
                    --edits "$edits" --period 4 --workers "$workers" --seed "$seed" --profile --csv)
                if $first; then printf '%s\n' "$rows"; first=false
                else printf '%s\n' "${rows#*$'\n'}"; fi
            done
        done
    done
done
