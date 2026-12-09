#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 3 ]]; then
    echo "usage: bash deferred_bypass.sh previous-qics current-qics bravyi_ham.csv" >&2
    exit 2
fi

first=true
for record in cycle_graph_35_n_35_nsteps_27 path_graph_25_n_25_nsteps_32 triangular_lattice_graph_6_n_28_nsteps_16; do
    for seed in 587 1949; do
        versions=(previous current)
        if [[ $seed == 1949 ]]; then versions=(current previous); fi
        for workload in 1:8:64:64 10:4:64:64 10:4:64:1 10:4:1:1; do
            IFS=: read -r batches variants edits alternate <<< "$workload"
            for version in "${versions[@]}"; do
                binary=$1
                if [[ $version == current ]]; then binary=$2; fi
                rows=$("$binary" "$3" "$record" --batches "$batches" --variants "$variants" \
                    --alternate-variants 1 --edits "$edits" --alternate-edits "$alternate" \
                    --defer-cache --bypass-edits 64 --seed "$seed" --profile --csv)
                if $first; then
                    printf 'version,%s\n' "${rows%%$'\n'*}"
                    first=false
                fi
                printf '%s\n' "${rows#*$'\n'}" | sed "s/^/$version,/"
            done
        done
    done
done
