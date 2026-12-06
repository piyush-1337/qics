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
};

using variant = std::vector<std::size_t>;
using batch = std::vector<variant>;

std::expected<std::vector<batch>, std::string> make_trace(std::size_t gates, const benchmark_options& options) {
    if (!options.batches || !options.variants || !options.edits || !options.period)
        return std::unexpected("batches, variants, edits and period must be positive");
    auto count = gates;
    std::size_t first = 0;
    if (options.region == "early" || options.region == "late") {
        count = gates / 2 + gates % 2;
        if (options.region == "late") first = gates - count;
    } else if (options.region != "all") {
        return std::unexpected("region must be all, early or late");
    }
    if (options.edits > count) return std::unexpected("more distinct edits than slots in the selected region");
    std::mt19937 random(options.seed);
    variant pool(count);
    std::iota(pool.begin(), pool.end(), first);
    std::vector<batch> trace(options.batches);
    for (auto& siblings : trace) {
        siblings.reserve(options.variants);
        for (unsigned index = 0; index < options.variants; ++index) {
            for (std::size_t edit = 0; edit < options.edits; ++edit) {
                std::uniform_int_distribution<std::size_t> choose(edit, count - 1);
                std::swap(pool[edit], pool[choose(random)]);
            }
            siblings.emplace_back(pool.begin(), pool.begin() + options.edits);
        }
    }
    return trace;
}
}
