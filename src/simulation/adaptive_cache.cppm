export module qics:edit.adaptive;
import :circuit;
import :edit.cache;
import :stim.tableau;
import std;

export namespace qics {
enum class reference_action { unchanged, replay, maintain, rebuild };

class adaptive_cache {
    circuit current;
    std::unique_ptr<edit_cache> reference;
    std::map<std::size_t, double> pending;
    double replayed_variants = 0;
    std::vector<std::size_t> prefix_axes;

    adaptive_cache(const circuit& input, std::unique_ptr<edit_cache> compiled)
        : current(input), reference(std::move(compiled)), prefix_axes{0} {
        for (std::size_t slot = 0; slot < input.gates.size(); ++slot) {
            auto turns = gate_types[static_cast<std::size_t>(input.gates[slot].kind)].turns;
            prefix_axes.push_back(prefix_axes.back() + (reference->can_edit(slot) ? turns : 0));
        }
    }

public:
    static std::expected<adaptive_cache, std::string> create(const circuit& input, edit_selection selected = std::nullopt) {
        auto compiled = edit_cache::create(input, selected);
        if (!compiled) return std::unexpected(compiled.error());
        return adaptive_cache(input, std::move(*compiled));
    }

    std::expected<void, std::string> retain(std::span<const std::size_t> slots) {
        for (auto slot : slots) {
            if (!reference->can_edit(slot)) return std::unexpected("gate slot is not editable");
        }
        for (auto slot : slots) {
            current.gates[slot].enabled = !current.gates[slot].enabled;
            if (!pending.erase(slot)) pending.emplace(slot, replayed_variants);
        }
        if (pending.empty()) replayed_variants = 0;
        return {};
    }

    std::expected<signed_tableau, std::string> evaluate(std::span<const std::size_t> slots = {}) const {
        if (pending.empty()) return reference->evaluate(slots);
        std::vector<std::size_t> edits;
        edits.reserve(pending.size() + slots.size());
        for (auto slot : pending | std::views::keys) edits.push_back(slot);
        edits.insert(edits.end(), slots.begin(), slots.end());
        return reference->evaluate(edits);
    }

    std::expected<reference_action, std::string> prepare(std::size_t variants) {
        if (!variants) return std::unexpected("expected a nonempty batch");
        if (pending.empty()) return reference_action::unchanged;
        double replay = 0;
        double maintain = 0;
        for (const auto& [slot, first_replay] : pending) {
            const double turns = prefix_axes[slot + 1] - prefix_axes[slot];
            const double apply = turns * 2 * current.qubits;
            replay += apply * (2.0 * variants + replayed_variants - first_replay);
            maintain += apply + turns * prefix_axes[slot];
        }
        const double rebuild = 128.0 * current.gates.size() + 2.0 * current.qubits * current.qubits;
        if (replay <= std::min(maintain, rebuild)) {
            replayed_variants += variants;
            return reference_action::replay;
        }
        if (maintain <= rebuild) {
            for (auto slot : pending | std::views::keys) {
                if (auto updated = reference->retain(slot); !updated) return std::unexpected(updated.error());
            }
            pending.clear();
            replayed_variants = 0;
            return reference_action::maintain;
        }
        auto compiled = edit_cache::create(current, reference->selected_slots());
        if (!compiled) return std::unexpected(compiled.error());
        reference = std::move(*compiled);
        pending.clear();
        replayed_variants = 0;
        return reference_action::rebuild;
    }
};
}
