export module qics:experiment.comparison;
import :circuit;
import :edit.cache;
import :stim.tableau;
import std;

namespace qics {
namespace {
enum class strategy { direct, frozen, periodic, maintained };
using batch = std::vector<std::size_t>;

void toggle(circuit& input, std::size_t slot) {
    input.gates[slot].enabled = !input.gates[slot].enabled;
}

void run(strategy mode, circuit input, const std::vector<batch>& trace, bool verify) {
    std::unique_ptr<edit_cache> cache;
    if (mode != strategy::direct) cache = std::make_unique<edit_cache>(input);
    std::set<std::size_t> pending;
    for (std::size_t round = 0; round < trace.size(); ++round) {
        for (auto slot : trace[round]) {
            if (mode == strategy::direct) {
                toggle(input, slot);
                compile(input);
                toggle(input, slot);
            } else {
                std::vector<std::size_t> edits(pending.begin(), pending.end());
                edits.push_back(slot);
                auto result = cache->evaluate(edits);
                if (verify) {
                    toggle(input, slot);
                    if (result != compile(input)) throw std::logic_error("cached variant disagrees with stim");
                    toggle(input, slot);
                }
            }
        }
        auto keep = trace[round].front();
        toggle(input, keep);
        if (mode == strategy::maintained) {
            cache->retain(keep);
        } else if (mode == strategy::periodic && (round + 1) % 8 == 0) {
            cache = std::make_unique<edit_cache>(input);
            pending.clear();
        } else if (mode != strategy::direct && !pending.erase(keep)) {
            pending.insert(keep);
        }
    }
}
}

export void compare(const circuit& input) {
    if (input.gates.empty()) throw std::invalid_argument("comparison needs at least one gate");
    std::mt19937 random(2501);
    std::vector<batch> trace(32, batch(32));
    for (auto& siblings : trace) {
        for (auto& slot : siblings) slot = random() % input.gates.size();
    }
    std::println("qubits={} gates={} batches=32 variants_per_batch=32 seed=2501", input.qubits, input.gates.size());
    for (const auto& [name, mode] : {std::pair{"direct", strategy::direct}, {"frozen", strategy::frozen},
                                     {"periodic-8", strategy::periodic}, {"maintained", strategy::maintained}}) {
        if (mode != strategy::direct) run(mode, input, trace, true);
        std::array<double, 5> times;
        for (auto& time : times) {
            auto start = std::chrono::steady_clock::now();
            run(mode, input, trace, false);
            time = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }
        std::ranges::sort(times);
        std::println("{}: {:.3f} ms median", name, times[2]);
    }
}
}
