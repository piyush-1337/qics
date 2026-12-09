import cli11;
import std;
import qics;

int main(int argc, char** argv) {
    CLI::App app{qics::project_name()};
    std::string path;
    std::optional<std::string> record;
    qics::benchmark_options options;
    bool csv_output = false;
    app.add_option("file", path, "OpenQASM file or CliffordOpt CSV")->required();
    bool verify = false;
    auto* check = app.add_flag("--verify-corpus", verify, "Check every CSV record and gate slot against Stim");
    std::size_t first = 1, last = std::numeric_limits<std::size_t>::max();
    bool progress = false;
    app.add_option("--first-record", first, "First data record to verify (1-based)")->check(CLI::PositiveNumber)->needs(check);
    app.add_option("--last-record", last, "Last data record to verify (inclusive)")->check(CLI::PositiveNumber)->needs(check);
    app.add_flag("--progress", progress, "Report each completed record to stderr")->needs(check);
    auto* benchmark = app.add_option_group("Benchmark");
    benchmark->add_option("--slots", options.slots, "Editable gate slots (zero-based, comma-separated)")->delimiter(',');
    benchmark->add_flag("--cache-selected", options.cache_selected, "Cache corrections only for the declared slots");
    benchmark->add_flag("--defer-cache", options.defer_cache, "Start adaptive evaluation directly in Stim for short batches");
    benchmark->add_option("--bypass-edits", options.bypass_edits, "Use direct Stim for warm adaptive batches at or above this edit count")->check(CLI::PositiveNumber);
    benchmark->add_option("--alternate-edits", options.alternate_edits, "Edit count on every second batch")->check(CLI::PositiveNumber);
    benchmark->add_flag("--auto-bypass", options.auto_bypass, "Estimate the warm bypass threshold from circuit size");
    benchmark->excludes(check);
    benchmark->add_option("record", record, "Circuit name in the CSV");
    benchmark->add_option("--batches", options.batches, "Number of batches")->check(CLI::PositiveNumber);
    benchmark->add_option("--variants", options.variants, "Variants per batch")->check(CLI::PositiveNumber);
    benchmark->add_option("--alternate-variants", options.alternate_variants, "Variant count on every second batch")->check(CLI::PositiveNumber);
    benchmark->add_flag("--csv", csv_output, "Write machine-readable benchmark results");
    benchmark->add_option("--edits", options.edits, "Distinct gate toggles per variant")->check(CLI::PositiveNumber);
    benchmark->add_option("--region", options.region, "Editable slots: all, early or late");
    benchmark->add_option("--period", options.period, "Batches between periodic rebuilds")->check(CLI::PositiveNumber);
    benchmark->add_option("--seed", options.seed, "Trace generator seed");
    benchmark->add_flag("--profile", options.profile, "Report phase times from an extra replay");
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        return app.exit(error);
    }
    if (verify) {
        auto result = qics::verify_corpus(path, first, last, progress);
        if (!result) {
            std::println(std::cerr, "{}: {}", path, result.error());
            return 1;
        }
        std::println("circuits={} slots={} signed_comparisons={}", result->circuits, result->slots, result->comparisons);
        return 0;
    }
    auto input = qics::read_circuit(path, record);
    if (!input) {
        std::println(std::cerr, "{}: {}", path, input.error());
        return 1;
    }
    if (auto result = qics::compare(*input, options, csv_output, record.value_or(path)); !result) {
        std::println(std::cerr, "{}", result.error());
        return 1;
    }
}
