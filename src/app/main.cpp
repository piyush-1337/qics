import qics;
import qics_cli;
import std;

int main(int argc, char **argv) {
  auto args = qics::cli::parse(argc, argv);
  if (!args)
    return args.error();
  const auto &path = args->path;
  if (auto *range = std::get_if<qics::cli::verification>(&args->command)) {
    auto result =
        qics::verify_corpus(path, range->first, range->last, range->progress);
    if (!result) {
      std::println(std::cerr, "{}: {}", path, result.error());
      return 1;
    }
    std::println("circuits={} slots={} signed_comparisons={}", result->circuits,
                 result->slots, result->comparisons);
    return 0;
  }
  const auto &[record, options, csv_output] =
      std::get<qics::cli::benchmark>(args->command);
  auto input = qics::read_circuit(path, record);
  if (!input) {
    std::println(std::cerr, "{}: {}", path, input.error());
    return 1;
  }
  if (auto result =
          qics::compare(*input, options, csv_output, record.value_or(path));
      !result) {
    std::println(std::cerr, "{}", result.error());
    return 1;
  }
}
