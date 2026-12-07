#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "usage: bash held_out.sh qics RL_SAT_circuits.csv" >&2
    exit 2
fi
binary=$1
dataset=$2
first=true
for record in rlf_list_7 opt_satsynth_1 heuristic_detsatsynth_3 opt_detsatsynth_6; do
    for seed in 101 7727 65537; do
        for workload in 1:1:all 2:2:all 4:4:all 8:8:all 16:16:all 1:16:all 1:16:early 1:16:late; do
            IFS=: read -r variants alternate region <<< "$workload"
            result=$("$binary" "$dataset" "$record" --batches 32 --edits 2 --period 8 --seed "$seed" \
                --variants "$variants" --alternate-variants "$alternate" --region "$region" --profile --csv)
            if $first; then
                printf '%s\n' "$result"
                first=false
            else
                printf '%s\n' "${result#*$'\n'}"
            fi
        done
    done
done
