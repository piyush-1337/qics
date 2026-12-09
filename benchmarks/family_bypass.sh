#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash family_bypass.sh qics bravyi_ham.csv" >&2
    exit 2
fi
source "$(dirname "$0")/family_records.sh"
first=true
for index in "${!records[@]}"; do
    for seed in 733 2357 3571; do
        for workers in 1 4; do
            for edits in 1 64; do
                modes=(off on)
                if (( (index + seed + workers) % 2 )); then modes=(on off); fi
                for mode in "${modes[@]}"; do
                    flags=()
                    if [[ $mode == on ]]; then flags=(--bypass-edits 64); fi
                    rows=$("$1" "$2" "${records[index]}" --batches 16 --variants 8 --edits "$edits" \
                        --alternate-edits 64 --period 4 --workers "$workers" --seed "$seed" --profile --csv "${flags[@]}")
                    if $first; then printf '%s\n' "$rows"; first=false
                    else printf '%s\n' "${rows#*$'\n'}"; fi
                done
            done
        done
    done
done
