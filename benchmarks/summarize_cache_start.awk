# Run with gawk --csv -f benchmarks/summarize_cache_start.awk results.csv
function fail(reason) {
    print reason > "/dev/stderr"
    invalid = 1
    exit 1
}
NR == 1 {
    for (i = 1; i <= NF; i++) col[$i] = i
    next
}
function field(name) {
    if (!(name in col)) fail("missing column " name)
    return $(col[name])
}
{
    strategy = field("strategy")
    if (strategy != "adaptive" && strategy != "direct") next
    edits = field("alternate_edits")
    variants = field("alternate_variants")
    group = edits "," variants "," field("workers")
    key = field("record") SUBSEP field("seed") SUBSEP group
    groups[key] = group
    deferred = field("defer_cache") == "true"
    if (strategy in times[key][deferred]) fail("duplicate timing at row " NR)
    value = field("median_ms")
    if (value <= 0) fail("invalid time at row " NR)
    times[key][deferred][strategy] = value
    if (strategy == "adaptive") {
        # A sparse singleton crosses the four-candidate threshold on batch eight.
        sparse = edits == 1
        bypass = deferred ? (sparse ? (variants == 1 ? 4 : 7) : 0) : (sparse ? 8 : 16)
        preparations = sparse ? (deferred && variants == 1 ? 5 : 8) : 0
        actual = field("unchanged") + field("replay") + field("maintain") + field("rebuild")
        cold = deferred && !sparse
        if (field("bypassed_batches") != bypass || actual != preparations ||
            field("cache_slots") != (cold ? 0 : field("gates")) || (cold && field("setup_ms") != 0))
            fail("unexpected cache state at row " NR)
    }
}
END {
    if (invalid) exit 1
    if (length(times) != 72) fail("expected 72 pairs")
    for (key in times) {
        if (length(times[key][0]) != 2 || length(times[key][1]) != 2) fail("incomplete pair")
        g = groups[key]
        eager = times[key][0]["adaptive"]
        late = times[key][1]["adaptive"]
        direct = times[key][1]["direct"]
        count[g]++
        setup_gain[g] += log(eager / late)
        direct_gain[g] += log(direct / late)
        wins[g] += (late < eager)
    }
    if (length(count) != 6) fail("expected six workloads")
    PROCINFO["sorted_in"] = "@ind_str_asc"
    print "alternate_edits,alternate_variants,workers,pairs,eager_over_deferred,direct_over_deferred,faster_than_eager"
    for (g in count) {
        if (count[g] != 12) fail("expected 12 pairs per workload")
        printf "%s,%d,%.3f,%.3f,%d\n", g, count[g], exp(setup_gain[g]/count[g]), exp(direct_gain[g]/count[g]), wins[g]
    }
}
