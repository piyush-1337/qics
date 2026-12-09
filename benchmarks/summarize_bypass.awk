# Run with gawk --csv -f benchmarks/summarize_bypass.awk results.csv
function fail(message) {
    print message > "/dev/stderr"
    invalid = 1
    exit 1
}

NR == 1 {
    for (i = 1; i <= NF; i++) col[$i] = i
    count = split("record seed gates edits alternate_edits workers batches variants bypass_edits strategy median_ms unchanged replay maintain rebuild bypassed_batches cache_slots", required, / +/)
    for (i = 1; i <= count; i++)
        if (!(required[i] in col)) fail("missing column " required[i])
    next
}

{
    edits = $(col["edits"])
    workers = $(col["workers"])
    cutoff = $(col["bypass_edits"])
    enabled = cutoff != ""
    strategy = $(col["strategy"])
    if ((enabled && cutoff != 64) || (edits != 1 && edits != 64) || (workers != 1 && workers != 4) ||
        $(col["alternate_edits"]) != 64 || $(col["batches"]) != 16 || $(col["variants"]) != 8)
        fail("unexpected workload at row " NR)
    key = $(col["record"]) SUBSEP $(col["seed"]) SUBSEP workers SUBSEP edits
    if (strategy in timing[key][enabled]) fail("duplicate strategy at row " NR)
    value = $(col["median_ms"])
    if (value <= 0 || strategy !~ /^(direct|frozen|periodic|maintained|adaptive)$/)
        fail("invalid timing at row " NR)
    timing[key][enabled][strategy] = value
    group[key] = edits "," workers
    if (strategy == "adaptive") {
        bypass = enabled ? (edits == 64 ? 16 : 8) : 0
        cached = $(col["unchanged"]) + $(col["replay"]) + $(col["maintain"]) + $(col["rebuild"])
        if ($(col["bypassed_batches"]) != bypass || cached != 16 - bypass || $(col["cache_slots"]) != $(col["gates"]))
            fail("unexpected cache decisions at row " NR)
    }
}

END {
    if (invalid) exit 1
    if (length(timing) != 216) fail("expected 216 matched pairs")
    for (key in timing) {
        if (length(timing[key][0]) != 5 || length(timing[key][1]) != 5) fail("incomplete pair")
        g = group[key]
        off = timing[key][0]["adaptive"]
        on = timing[key][1]["adaptive"]
        direct = timing[key][1]["direct"]
        n[g]++
        gain[g] += log(off / on)
        relative[g] += log(direct / on)
        wins[g] += (on < off)
        beats_direct[g] += (on < direct)
    }
    print "edits,workers,pairs,off_over_on,direct_over_on,faster_than_off,faster_than_direct"
    PROCINFO["sorted_in"] = "@ind_str_asc"
    for (g in n) {
        if (n[g] != 54) fail("incomplete workload " g)
        printf "%s,%d,%.3f,%.3f,%d,%d\n", g, n[g], exp(gain[g] / n[g]), exp(relative[g] / n[g]), wins[g], beats_direct[g]
    }
}
