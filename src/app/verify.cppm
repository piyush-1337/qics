export module qics:experiment.verify;
import :input.cliffordopt;
import :edit.cache;
import :stim.tableau;
import :circuit;
import std;

export namespace qics {
struct corpus_counts {
    std::size_t circuits{}, slots{}, comparisons{};
};

std::expected<corpus_counts, std::string> verify_corpus(const std::filesystem::path& path,
    std::size_t first = 1, std::size_t last = std::numeric_limits<std::size_t>::max(), bool progress = false) {
    corpus_counts counts;
    auto scanned = visit_circuits(path, [&](std::string_view name, circuit input) -> std::expected<void, std::string> {
        auto cached = edit_cache::create(input);
        if (!cached) return std::unexpected(cached.error());
        auto compare = [&](std::span<const std::size_t> slots) -> std::expected<void, std::string> {
            auto actual = (*cached)->evaluate(slots);
            if (!actual) return std::unexpected(actual.error());
            auto expected = compile(input);
            if (!expected) return std::unexpected(expected.error());
            if (*actual != *expected) return std::unexpected("signed tableau mismatch");
            ++counts.comparisons;
            return {};
        };
        const auto size = input.gates.size();
        for (unsigned round = 0; round < (size ? 2u : 1u); ++round) {
            if (round) {
                auto keep = size / 2;
                if (auto kept = (*cached)->retain(keep); !kept) return kept;
                input.gates[keep].enabled = !input.gates[keep].enabled;
            }
            if (auto base = compare({}); !base) return std::unexpected(std::format("round {} base: {}", round, base.error()));
            for (std::size_t slot = 0; slot < size; ++slot) {
                input.gates[slot].enabled = !input.gates[slot].enabled;
                if (auto test = compare(std::array{slot}); !test)
                    return std::unexpected(std::format("round {} slot {}: {}", round, slot, test.error()));
                input.gates[slot].enabled = !input.gates[slot].enabled;
            }
        }
        ++counts.circuits;
        counts.slots += size;
        if (progress) std::println(std::cerr, "verified record={} name={} slots={} signed_comparisons={}",
            first + counts.circuits - 1, name, counts.slots, counts.comparisons);
        return {};
    }, first, last);
    if (!scanned) return std::unexpected(scanned.error());
    if (!counts.circuits) return std::unexpected("no circuit records");
    return counts;
}
}
