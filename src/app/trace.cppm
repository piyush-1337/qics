export module qics:experiment.trace;
import std;

export namespace qics {
struct benchmark_options {
  unsigned batches = 32;
  unsigned variants = 32;
  unsigned edits = 1;
  unsigned period = 8;
  std::uint32_t seed = 2501;
  std::string region = "all";
  bool profile = false;
  std::optional<unsigned> alternate_variants;
  std::vector<std::size_t> slots;
  bool cache_selected = false;
  bool defer_cache = false;
  std::optional<unsigned> bypass_edits, alternate_edits;
  bool auto_bypass = false;
  unsigned workers = 1;

  std::optional<std::size_t> bypass_threshold(std::size_t gates,
                                              std::size_t qubits) const {
    if (!auto_bypass || !qubits)
      return bypass_edits;
    return static_cast<std::size_t>(std::ceil(22.0 + 0.42 * gates / qubits));
  }
};

using variant = std::vector<std::size_t>;
using batch = std::vector<variant>;

std::expected<std::vector<batch>, std::string>
make_trace(std::size_t gates, const benchmark_options &options) {
  if (!options.workers)
    return std::unexpected("workers must be positive");
  if (!options.batches || !options.variants || !options.edits ||
      !options.period || options.alternate_variants == 0)
    return std::unexpected(
        "batches, variants, edits and period must be positive");
  auto count = gates;
  std::size_t first = 0;
  if (options.region == "early" || options.region == "late") {
    count = gates / 2 + gates % 2;
    if (options.region == "late")
      first = gates - count;
  } else if (options.region != "all") {
    return std::unexpected("region must be all, early or late");
  }
  std::mt19937 random(options.seed);
  variant pool = options.slots;
  if (pool.empty()) {
    if (options.cache_selected)
      return std::unexpected("--cache-selected requires explicit --slots");
    pool.resize(count);
    std::iota(pool.begin(), pool.end(), first);
  } else {
    if (options.region != "all")
      return std::unexpected("use either explicit slots or a region");
    std::ranges::sort(pool);
    if (pool.back() >= gates || std::ranges::adjacent_find(pool) != pool.end())
      return std::unexpected("editable slots must be distinct and in range");
    count = pool.size();
  }
  if (options.bypass_edits == 0 || options.alternate_edits == 0)
    return std::unexpected("edit thresholds must be positive");
  if (options.auto_bypass && options.bypass_edits)
    return std::unexpected("choose either --auto-bypass or --bypass-edits");
  if (std::max(options.edits, options.alternate_edits.value_or(options.edits)) >
      count)
    return std::unexpected("more distinct edits than editable slots");
  std::vector<batch> trace(options.batches);
  for (std::size_t round = 0; round < trace.size(); ++round) {
    auto &siblings = trace[round];
    auto variants = round % 2
                        ? options.alternate_variants.value_or(options.variants)
                        : options.variants;
    auto edits = round % 2 ? options.alternate_edits.value_or(options.edits)
                           : options.edits;
    siblings.reserve(variants);
    for (unsigned index = 0; index < variants; ++index) {
      for (std::size_t edit = 0; edit < edits; ++edit) {
        std::uniform_int_distribution<std::size_t> choose(edit, count - 1);
        std::swap(pool[edit], pool[choose(random)]);
      }
      siblings.emplace_back(pool.begin(), pool.begin() + edits);
    }
  }
  return trace;
}
} // namespace qics
