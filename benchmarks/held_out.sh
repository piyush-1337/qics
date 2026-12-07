#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "usage: bash held_out.sh qics RL_SAT_circuits.csv [initial|confirmation]" >&2
    exit 2
fi
binary=$1
dataset=$2
first=true
case ${3:-initial} in
    initial)
        records=(rlf_list_7 opt_satsynth_1 heuristic_detsatsynth_3 opt_detsatsynth_6)
        seeds=(101 7727 65537);;
    confirmation)
        records=(opt_satsynth_2 heuristic_satsynth_9 heuristic_detsatsynth_7 opt_detsatsynth_2)
        seeds=(337 2027 4099);;
    *) echo "unknown evaluation split: $3" >&2; exit 2;;
esac
for record in "${records[@]}"; do
    for seed in "${seeds[@]}"; do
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
