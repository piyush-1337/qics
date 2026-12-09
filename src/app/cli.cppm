export module qics_cli;
import cli11;
import qics;
import std;

export namespace qics::cli {
struct verification {
  std::size_t first = 1;
  std::size_t last = std::numeric_limits<std::size_t>::max();
  bool progress = false;
};

struct benchmark {
  std::optional<std::string> record;
  benchmark_options options;
  bool csv_output = false;
};

struct arguments {
  std::string path;
  std::variant<verification, benchmark> command;
};
} // namespace qics::cli

namespace qics::cli {
namespace {
void add_benchmark_options(CLI::Option_group &group, benchmark &request) {
  auto &options = request.options;
  group
      .add_option("--slots", options.slots,
                  "Editable gate slots (zero-based, comma-separated)")
      ->delimiter(',');
  group.add_flag("--cache-selected", options.cache_selected,
                 "Cache corrections only for the declared slots");
  group.add_flag(
      "--defer-cache", options.defer_cache,
      "Start adaptive evaluation directly in Stim for short batches");
  group
      .add_option("--bypass-edits", options.bypass_edits,
                  "Use direct Stim for warm adaptive batches at or above this "
                  "edit count")
      ->check(CLI::PositiveNumber);
  group
      .add_option("--alternate-edits", options.alternate_edits,
                  "Edit count on every second batch")
      ->check(CLI::PositiveNumber);
  group.add_flag("--auto-bypass", options.auto_bypass,
                 "Estimate the warm bypass threshold from circuit size");
  group.add_option("record", request.record, "Circuit name in the CSV");
  group.add_option("--batches", options.batches, "Number of batches")
      ->check(CLI::PositiveNumber);
  group
      .add_option("--workers", options.workers, "Maximum CPU workers per batch")
      ->check(CLI::PositiveNumber);
  group.add_option("--variants", options.variants, "Variants per batch")
      ->check(CLI::PositiveNumber);
  group
      .add_option("--alternate-variants", options.alternate_variants,
                  "Variant count on every second batch")
      ->check(CLI::PositiveNumber);
  group.add_flag("--csv", request.csv_output,
                 "Write machine-readable benchmark results");
  group
      .add_option("--edits", options.edits, "Distinct gate toggles per variant")
      ->check(CLI::PositiveNumber);
  group.add_option("--region", options.region,
                   "Editable slots: all, early or late");
  group
      .add_option("--period", options.period,
                  "Batches between periodic rebuilds")
      ->check(CLI::PositiveNumber);
  group.add_option("--seed", options.seed, "Trace generator seed");
  group.add_flag("--profile", options.profile,
                 "Report phase times from an extra replay");
}
} // namespace

export std::expected<arguments, int> parse(int argc, char **argv) {
  CLI::App app{project_name()};
  std::string path;
  verification range;
  benchmark request;
  app.add_option("file", path, "OpenQASM file or CliffordOpt CSV")->required();
  bool verify = false;
  auto *check =
      app.add_flag("--verify-corpus", verify,
                   "Check every CSV record and gate slot against Stim");
  app.add_option("--first-record", range.first,
                 "First data record to verify (1-based)")
      ->check(CLI::PositiveNumber)
      ->needs(check);
  app.add_option("--last-record", range.last,
                 "Last data record to verify (inclusive)")
      ->check(CLI::PositiveNumber)
      ->needs(check);
  app.add_flag("--progress", range.progress,
               "Report each completed record to stderr")
      ->needs(check);

  auto *group = app.add_option_group("Benchmark");
  add_benchmark_options(*group, request);
  group->excludes(check);
  try {
    app.parse(argc, argv);
  } catch (const CLI::ParseError &error) {
    return std::unexpected(app.exit(error));
  }
  if (verify)
    return arguments{std::move(path), range};
  return arguments{std::move(path), std::move(request)};
}
} // namespace qics::cli
