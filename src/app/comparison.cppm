export module qics:experiment.comparison;
import :circuit;
import :edit.cache;
import :stim.tableau;
import :experiment.trace;
import :experiment.timing;
import std;

namespace qics {
namespace {
enum class strategy { direct, frozen, periodic, maintained };

void toggle(circuit& input, const variant& slots) {
    for (auto slot : slots) input.gates[slot].enabled = !input.gates[slot].enabled;
}

std::expected<void, std::string> run(strategy mode, circuit input, const std::vector<batch>& trace,
                                     unsigned period, bool verify) {
    std::unique_ptr<edit_cache> cache;
    auto rebuild = [&]() -> std::expected<void, std::string> {
        auto next = edit_cache::create(input);
        if (!next) return std::unexpected(next.error());
        cache = std::move(*next);
        return {};
    };
    if (mode != strategy::direct) {
        detail::phase_timer timer(&detail::phase_times::setup);
        if (auto result = rebuild(); !result) return result;
    }
    std::set<std::size_t> pending;
    for (std::size_t round = 0; round < trace.size(); ++round) {
        auto evaluate_batch = [&]() -> std::expected<void, std::string> {
            detail::phase_timer timer(&detail::phase_times::variants);
            for (const auto& slots : trace[round]) {
                if (mode == strategy::direct) {
                    toggle(input, slots);
                    if (auto result = compile(input); !result) return std::unexpected(result.error());
                    toggle(input, slots);
                } else {
                    std::vector<std::size_t> edits(pending.begin(), pending.end());
                    edits.insert(edits.end(), slots.begin(), slots.end());
                    auto result = cache->evaluate(edits);
                    if (!result) return std::unexpected(result.error());
                    if (verify) {
                        toggle(input, slots);
                        if (result != compile(input)) return std::unexpected("cached variant disagrees with stim");
                        toggle(input, slots);
                    }
                }
            }
            return {};
        };
        if (auto result = evaluate_batch(); !result) return result;
        detail::phase_timer timer(&detail::phase_times::maintenance);
        const auto& keep = trace[round].front();
        toggle(input, keep);
        if (mode == strategy::maintained) {
            for (auto slot : keep) {
                if (auto result = cache->retain(slot); !result) return result;
            }
        } else if (mode == strategy::periodic && (round + 1) % period == 0) {
            if (auto result = rebuild(); !result) return result;
            pending.clear();
        } else if (mode != strategy::direct) {
            for (auto slot : keep) {
                if (!pending.erase(slot)) pending.insert(slot);
            }
        }
    }
    return {};
}
}

export std::expected<void, std::string> compare(const circuit& input, const benchmark_options& options = {}) {
    auto trace = make_trace(input.gates.size(), options);
    if (!trace) return std::unexpected(trace.error());
    std::println("qubits={} gates={} batches={} variants={} edits={} region={} period={} seed={}",
                 input.qubits, input.gates.size(), options.batches, options.variants, options.edits,
                 options.region, options.period, options.seed);
    double direct_ms = 0;
    for (const auto& [name, mode] : {std::pair{"direct", strategy::direct}, {"frozen", strategy::frozen},
                                     {"periodic", strategy::periodic}, {"maintained", strategy::maintained}}) {
        if (mode != strategy::direct) {
            if (auto result = run(mode, input, *trace, options.period, true); !result) return result;
        }
        std::array<double, 5> times;
        for (auto& time : times) {
            auto start = std::chrono::steady_clock::now();
            if (auto result = run(mode, input, *trace, options.period, false); !result) return result;
            time = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }
        std::ranges::sort(times);
        if (mode == strategy::direct) direct_ms = times[2];
        std::println("{}: {:.3f} ms median, {:.2f}x vs direct", name, times[2], direct_ms / times[2]);
        if (options.profile) {
            detail::phase_times times_by_phase;
            detail::profile_scope profile(times_by_phase);
            if (auto result = run(mode, input, *trace, options.period, false); !result) return result;
            auto ms = [](auto duration) { return std::chrono::duration<double, std::milli>(duration).count(); };
            std::println("  profile (ms): setup={:.3f} evaluate={:.3f} output={:.3f} maintenance={:.3f}",
                         ms(times_by_phase.setup), ms(times_by_phase.variants - times_by_phase.output),
                         ms(times_by_phase.output), ms(times_by_phase.maintenance));
        }
    }
    return {};
}
}
