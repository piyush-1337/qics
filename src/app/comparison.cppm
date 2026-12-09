export module qics:experiment.comparison;
import :circuit;
import :edit.cache;
import :edit.adaptive;
import :stim.tableau;
import :experiment.trace;
import :experiment.batch;
import :experiment.timing;
import :experiment.results;
import std;

namespace qics {
namespace {
enum class strategy { direct, frozen, periodic, maintained, adaptive };

void toggle(circuit &input, const variant &slots) {
  for (auto slot : slots)
    input.gates[slot].enabled = !input.gates[slot].enabled;
}

std::expected<void, std::string> run(strategy mode, circuit input,
                                     const std::vector<batch> &trace,
                                     const benchmark_options &options,
                                     bool verify, edit_selection selected,
                                     cache_storage *storage = nullptr) {
  std::unique_ptr<edit_cache> cache;
  std::optional<adaptive_cache> adaptive;
  auto rebuild = [&]() -> std::expected<void, std::string> {
    auto next = edit_cache::create(input, selected);
    if (!next)
      return std::unexpected(next.error());
    cache = std::move(*next);
    return {};
  };
  auto start_adaptive = [&]() -> std::expected<void, std::string> {
    auto created = adaptive_cache::create(input, selected);
    if (!created)
      return std::unexpected(created.error());
    adaptive.emplace(std::move(*created));
    return {};
  };
  if (mode == strategy::adaptive && !options.defer_cache) {
    detail::phase_timer timer(&detail::phase_times::setup);
    if (auto result = start_adaptive(); !result)
      return result;
  } else if (mode != strategy::direct && mode != strategy::adaptive) {
    detail::phase_timer timer(&detail::phase_times::setup);
    if (auto result = rebuild(); !result)
      return result;
  }
  std::set<std::size_t> pending;
  std::size_t cold_cache_candidates = 0;
  const auto threshold =
      options.bypass_threshold(input.gates.size(), input.qubits);
  for (std::size_t round = 0; round < trace.size(); ++round) {
    const bool dense = threshold && trace[round].front().size() >= *threshold;
    if (mode == strategy::adaptive && !adaptive && !dense) {
      if (trace[round].size() >= 4 - cold_cache_candidates) {
        detail::phase_timer timer(&detail::phase_times::setup);
        if (auto result = start_adaptive(); !result)
          return result;
      } else {
        cold_cache_candidates += trace[round].size();
      }
    }
    const bool bypass = adaptive && dense;
    if (bypass && detail::active_profile)
      ++detail::active_profile->bypassed;
    if (adaptive && !bypass) {
      detail::phase_timer timer(&detail::phase_times::maintenance);
      auto action = adaptive->prepare(trace[round].size());
      if (!action)
        return std::unexpected(action.error());
      if (detail::active_profile)
        ++detail::active_profile->actions[static_cast<std::size_t>(*action)];
    }
    const bool direct = mode == strategy::direct ||
                        (mode == strategy::adaptive && !adaptive) || bypass;
    auto evaluate_range =
        [&](std::span<const variant> siblings,
            circuit &scratch) -> std::expected<void, std::string> {
      for (const auto &slots : siblings) {
        if (direct) {
          toggle(scratch, slots);
          auto result = compile(scratch);
          if (!result)
            return std::unexpected(result.error());
          if (verify && bypass && adaptive->evaluate(slots) != result)
            return std::unexpected(
                "bypassed variant disagrees with retained reference");
          toggle(scratch, slots);
        } else {
          auto result = [&]() {
            if (adaptive)
              return adaptive->evaluate(slots);
            if (pending.empty())
              return cache->evaluate(slots);
            std::vector<std::size_t> edits(pending.begin(), pending.end());
            edits.insert(edits.end(), slots.begin(), slots.end());
            return cache->evaluate(edits);
          }();
          if (!result)
            return std::unexpected(result.error());
          if (verify) {
            toggle(scratch, slots);
            if (result != compile(scratch))
              return std::unexpected("cached variant disagrees with stim");
            toggle(scratch, slots);
          }
        }
      }
      return {};
    };
    if (auto result =
            detail::evaluate_siblings(trace[round], options.workers, input,
                                      direct || verify, evaluate_range);
        !result)
      return result;
    detail::phase_timer timer(&detail::phase_times::maintenance);
    const auto &keep = trace[round].front();
    toggle(input, keep);
    if (adaptive) {
      if (auto result = adaptive->retain(keep); !result)
        return result;
    } else if (mode == strategy::maintained) {
      for (auto slot : keep) {
        if (auto result = cache->retain(slot); !result)
          return result;
      }
    } else if (mode == strategy::periodic &&
               (round + 1) % options.period == 0) {
      if (auto result = rebuild(); !result)
        return result;
      pending.clear();
    } else if (mode == strategy::frozen || mode == strategy::periodic) {
      for (auto slot : keep) {
        if (!pending.erase(slot))
          pending.insert(slot);
      }
    }
  }
  if (storage && adaptive)
    *storage = adaptive->reference_storage();
  else if (storage && cache)
    *storage = cache->storage_usage();
  return {};
}
} // namespace

export std::expected<void, std::string>
compare(const circuit &input, const benchmark_options &options = {},
        bool csv_output = false, std::string_view record = {}) {
  auto trace = make_trace(input.gates.size(), options);
  if (!trace)
    return std::unexpected(trace.error());
  edit_selection selected;
  if (options.cache_selected)
    selected = options.slots;
  constexpr std::array modes{strategy::direct, strategy::frozen,
                             strategy::periodic, strategy::maintained,
                             strategy::adaptive};
  std::array<detail::result_row, modes.size()> rows{
      {{"direct"}, {"frozen"}, {"periodic"}, {"maintained"}, {"adaptive"}}};
  for (auto mode : modes) {
    if (auto result = run(mode, input, *trace, options,
                          mode != strategy::direct, selected);
        !result)
      return result;
  }
  for (std::size_t trial = 0; trial < rows.front().elapsed.size(); ++trial) {
    for (std::size_t offset = 0; offset < modes.size(); ++offset) {
      const auto index = (trial + offset) % modes.size();
      const auto start = detail::clock::now();
      if (auto result =
              run(modes[index], input, *trace, options, false, selected);
          !result)
        return result;
      rows[index].elapsed[trial] = std::chrono::duration<double, std::milli>(
                                       detail::clock::now() - start)
                                       .count();
    }
  }
  for (std::size_t index = 0; index < modes.size(); ++index) {
    auto &row = rows[index];
    std::ranges::sort(row.elapsed);
    if (!options.profile)
      continue;
    detail::phase_times times;
    detail::profile_scope profile(times);
    if (auto result = run(modes[index], input, *trace, options, false, selected,
                          &row.reference);
        !result)
      return result;
    auto ms = [](auto duration) {
      return std::chrono::duration<double, std::milli>(duration).count();
    };
    row.setup = ms(times.setup);
    row.evaluate = ms(times.variants - times.output);
    row.batch_wall = ms(times.batch_wall);
    row.output = ms(times.output);
    row.maintenance = ms(times.maintenance);
    row.actions = times.actions;
    row.bypassed = times.bypassed;
  }
  detail::print_results(rows, input.qubits, input.gates.size(), options,
                        csv_output, record);
  return {};
}
} // namespace qics
