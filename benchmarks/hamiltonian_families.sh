#!/usr/bin/env bash
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "usage: bash hamiltonian_families.sh qics bravyi_ham.csv" >&2
    exit 2
fi
source "$(dirname "$0")/family_records.sh"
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
