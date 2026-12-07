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
    app.add_option("record", record, "Circuit name in the CSV");
    app.add_option("--batches", options.batches, "Number of batches")->check(CLI::PositiveNumber);
    app.add_option("--variants", options.variants, "Variants per batch")->check(CLI::PositiveNumber);
    app.add_option("--alternate-variants", options.alternate_variants, "Variant count on every second batch")->check(CLI::PositiveNumber);
    app.add_flag("--csv", csv_output, "Write machine-readable benchmark results");
    app.add_option("--edits", options.edits, "Distinct gate toggles per variant")->check(CLI::PositiveNumber);
    app.add_option("--region", options.region, "Editable slots: all, early or late");
    app.add_option("--period", options.period, "Batches between periodic rebuilds")->check(CLI::PositiveNumber);
    app.add_option("--seed", options.seed, "Trace generator seed");
    app.add_flag("--profile", options.profile, "Report phase times from an extra replay");
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        return app.exit(error);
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
