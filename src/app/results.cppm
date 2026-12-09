module qics:experiment.results;
import :experiment.trace;
import :edit.cache;
import std;

namespace qics::detail {
struct result_row {
  std::string_view strategy;
  std::array<double, 5> elapsed{};
  double setup{}, evaluate{}, output{}, maintenance{};
  double batch_wall{};
  std::array<std::size_t, 4> actions{};
  std::size_t bypassed{};
  cache_storage reference;
};

void print_results(const std::array<result_row, 5> &rows, std::size_t qubits,
                   std::size_t gates, const benchmark_options &options,
                   bool csv_output, std::string_view record);
} // namespace qics::detail
