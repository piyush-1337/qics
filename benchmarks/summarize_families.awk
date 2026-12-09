# Run with gawk --csv -f benchmarks/summarize_families.awk results.csv
function fail(message) {
    print message > "/dev/stderr"
    invalid = 1
    exit 1
}

NR == 1 {
    for (i = 1; i <= NF; i++) column[$i] = i
    n = split("record seed variants alternate_variants edits workers strategy median_ms", fields, / +/)
    for (i = 1; i <= n; i++)
        if (!(fields[i] in column)) fail("missing column " fields[i])
    next
}

{
    shape = $(column["variants"]) "," $(column["alternate_variants"]) "," $(column["edits"]) "," $(column["workers"])
    trace = $(column["record"]) SUBSEP $(column["seed"]) SUBSEP shape
    strategy = $(column["strategy"])
    value = $(column["median_ms"])
    if (strategy !~ /^(direct|frozen|periodic|maintained|adaptive)$/ || value <= 0)
        fail("invalid timing at row " NR)
    if (strategy in times[trace]) fail("duplicate strategy at row " NR)
    times[trace][strategy] = value
    shapes[trace] = shape
}

END {
    if (invalid) exit 1
    if (length(times) != 540) fail("expected 540 traces")
    for (trace in times) {
        if (length(times[trace]) != 5) fail("incomplete trace " trace)
        best = times[trace]["direct"]
        for (strategy in times[trace])
            if (strategy != "adaptive" && times[trace][strategy] < best)
                best = times[trace][strategy]
        shape = shapes[trace]
        adaptive = times[trace]["adaptive"]
        ratio = times[trace]["direct"] / adaptive
        samples[shape]++
        direct_log[shape] += log(ratio)
        fixed_log[shape] += log(best / adaptive)
        faster[shape] += (ratio > 1)
        competitive[shape] += (adaptive <= 1.1 * best)
    }
    if (length(samples) != 10) fail("expected ten workloads")
    for (shape in samples)
        if (samples[shape] != 54) fail("incomplete workload " shape)
    print "variants,alternate_variants,edits,workers,traces,direct_over_adaptive,best_fixed_over_adaptive,faster_than_direct,within_10pct_of_best_fixed"
    PROCINFO["sorted_in"] = "@ind_str_asc"
    for (shape in samples)
        printf "%s,%d,%.3f,%.3f,%d,%d\n", shape, samples[shape], exp(direct_log[shape] / samples[shape]), exp(fixed_log[shape] / samples[shape]), faster[shape], competitive[shape]
}
