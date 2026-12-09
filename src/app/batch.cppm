module;
#include <omp.h>
module qics:experiment.batch;
import :circuit;
import :experiment.timing;
import :experiment.trace;
import std;

namespace qics::detail {
using batch_result = std::expected<void, std::string>;
using evaluate_range =
    std::function_ref<batch_result(std::span<const variant>, circuit &)>;

batch_result evaluate_siblings(const batch &siblings, unsigned workers,
                               circuit &current, bool needs_circuit,
                               evaluate_range evaluate) {
  phase_timer wall(&phase_times::batch_wall);
  auto count = std::min<std::size_t>(workers, siblings.size());
  if (count > 1)
    count = std::min<std::size_t>(count, omp_get_max_threads());
  if (count == 1) {
    phase_timer timer(&phase_times::variants);
    return evaluate(siblings, current);
  }

  struct worker_result {
    batch_result status;
    phase_times times;
  };
  std::vector<worker_result> results(count);
  const bool profile = active_profile != nullptr;
  const auto width = siblings.size() / count;
  const auto extra = siblings.size() % count;
#pragma omp parallel for num_threads(count) schedule(static)
  for (std::size_t index = 0; index < count; ++index) {
    auto &result = results[index];
    std::optional<profile_scope> worker_profile;
    if (profile)
      worker_profile.emplace(result.times);
    phase_timer timer(&phase_times::variants);
    auto scratch = needs_circuit ? current : circuit{};
    const auto begin = index * width + std::min(index, extra);
    result.status = evaluate(
        std::span(siblings).subspan(begin, width + (index < extra)), scratch);
  }
  for (auto &result : results) {
    if (!result.status)
      return std::unexpected(std::move(result.status.error()));
    if (profile) {
      active_profile->variants += result.times.variants;
      active_profile->output += result.times.output;
    }
  }
  return {};
}
} // namespace qics::detail
