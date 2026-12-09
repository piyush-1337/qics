module;
#include <csv.hpp>
module qics;
import :experiment.results;
import std;

namespace qics::detail {
void print_results(const std::array<result_row, 5> &rows, std::size_t qubits,
                   std::size_t gates, const benchmark_options &options,
                   bool csv_output, std::string_view record) {
  const auto alternate = options.alternate_variants.value_or(options.variants);
  const auto threshold = options.bypass_threshold(gates, qubits);
  if (csv_output) {
    auto writer = csv::make_csv_writer(std::cout);
    writer << std::array{"record",
                         "qubits",
                         "gates",
                         "batches",
                         "variants",
                         "alternate_variants",
                         "edits",
                         "region",
                         "period",
                         "seed",
                         "strategy",
                         "median_ms",
                         "speedup",
                         "setup_ms",
                         "evaluate_ms",
                         "output_ms",
                         "maintenance_ms",
                         "unchanged",
                         "replay",
                         "maintain",
                         "rebuild",
                         "slots",
                         "cache_selected",
                         "defer_cache",
                         "alternate_edits",
                         "bypass_edits",
                         "bypassed_batches",
                         "auto_bypass",
                         "workers",
                         "batch_wall_ms",
                         "cache_slots",
                         "cache_axes",
                         "cache_tableau_bytes",
                         "cache_axis_bytes",
                         "cache_structure_bytes",
                         "cache_bytes"};
    for (const auto &row : rows) {
      std::vector<std::string> fields{
          std::string(record),
          std::to_string(qubits),
          std::to_string(gates),
          std::to_string(options.batches),
          std::to_string(options.variants),
          std::to_string(alternate),
          std::to_string(options.edits),
          options.region,
          std::to_string(options.period),
          std::to_string(options.seed),
          std::string(row.strategy),
          std::format("{:.6f}", row.elapsed[2]),
          std::format("{:.6f}", rows[0].elapsed[2] / row.elapsed[2])};
      for (auto time : {row.setup, row.evaluate, row.output, row.maintenance})
        fields.push_back(options.profile ? std::format("{:.6f}", time) : "");
      for (auto count : row.actions)
        fields.push_back(options.profile && row.strategy == "adaptive"
                             ? std::to_string(count)
                             : "");
      fields.push_back(std::format("{}", options.slots));
      fields.push_back(options.cache_selected ? "true" : "false");
      fields.push_back(options.defer_cache ? "true" : "false");
      fields.push_back(
          std::to_string(options.alternate_edits.value_or(options.edits)));
      fields.push_back(threshold ? std::to_string(*threshold) : "");
      fields.push_back(options.profile && row.strategy == "adaptive"
                           ? std::to_string(row.bypassed)
                           : "");
      fields.push_back(options.auto_bypass ? "true" : "false");
      fields.push_back(std::to_string(options.workers));
      fields.push_back(options.profile ? std::format("{:.6f}", row.batch_wall)
                                       : "");
      const auto &cache = row.reference;
      for (auto count :
           {cache.slots, cache.axes, cache.tableau_bytes, cache.axis_bytes,
            cache.structure_bytes, cache.bytes()})
        fields.push_back(options.profile ? std::to_string(count) : "");
      writer << fields;
    }
    return;
  }
  std::println("qubits={} gates={} batches={} variants={} alternate={} "
               "edits={} region={} period={} seed={}",
               qubits, gates, options.batches, options.variants, alternate,
               options.edits, options.region, options.period, options.seed);
  if (!options.slots.empty())
    std::println("editable slots={} cache_selected={}", options.slots,
                 options.cache_selected);
  if (options.defer_cache)
    std::println("adaptive start: deferred");
  if (options.workers > 1)
    std::println("maximum workers per batch={}", options.workers);
  if (options.alternate_edits)
    std::println("alternate edits={}", *options.alternate_edits);
  if (threshold)
    std::println("warm bypass threshold={} ({})", *threshold,
                 options.auto_bypass ? "estimated" : "manual");
  for (const auto &row : rows) {
    std::println("{}: {:.3f} ms median, {:.2f}x vs direct", row.strategy,
                 row.elapsed[2], rows[0].elapsed[2] / row.elapsed[2]);
    if (!options.profile)
      continue;
    std::println("  retained cache: {} bytes ({} slots, {} axes)",
                 row.reference.bytes(), row.reference.slots,
                 row.reference.axes);
    if (options.workers > 1)
      std::println("  batch wall time={:.3f} ms (evaluation and output below "
                   "sum worker times)",
                   row.batch_wall);
    std::println("  profile (ms): setup={:.3f} evaluate={:.3f} output={:.3f} "
                 "maintenance={:.3f}",
                 row.setup, row.evaluate, row.output, row.maintenance);
    if (row.strategy == "adaptive") {
      const auto &[unchanged, replay, maintain, rebuild] = row.actions;
      std::println("  decisions: unchanged={} replay={} maintain={} rebuild={}",
                   unchanged, replay, maintain, rebuild);
      if (threshold)
        std::println("  bypassed batches={}", row.bypassed);
    }
  }
}
} // namespace qics::detail
