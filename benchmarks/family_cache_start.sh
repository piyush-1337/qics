#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash family_cache_start.sh qics bravyi_ham.csv" >&2
    exit 2
fi
source "$(dirname "$0")/family_records.sh"
first=true
# The middle of each three-record sample is the median record in file order.
for ((i=1; i<${#records[@]}; i+=3)); do
    for seed in 733 2357; do
        modes=(eager deferred)
        if [[ $seed == 2357 ]]; then modes=(deferred eager); fi
        for workers in 1 4; do
            for workload in 64:8 1:8 1:1; do
                IFS=: read -r edits variants <<< "$workload"
                for mode in "${modes[@]}"; do
                    flags=()
                    if [[ $mode == deferred ]]; then flags=(--defer-cache); fi
                    rows=$("$1" "$2" "${records[i]}" --batches 16 --variants 8 --edits 64 \
                        --alternate-edits "$edits" --alternate-variants "$variants" --period 4 \
                        --workers "$workers" --seed "$seed" --bypass-edits 64 --profile --csv "${flags[@]}")
                    if $first; then printf '%s\n' "$rows"; first=false
                    else printf '%s\n' "${rows#*$'\n'}"; fi
                done
            done
        done
    done
done
