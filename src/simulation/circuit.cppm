export module qics:circuit;
import std;

export namespace qics {
enum class gate { h, s, cx, cz, x, z, swap, id };

struct gate_description {
    std::string_view qasm;
    std::string_view stim;
    bool paired;
    unsigned turns;
};

inline constexpr std::array<gate_description, 8> gate_types{{
    {"h", "H", false, 3}, {"s", "S", false, 1}, {"cx", "CX", true, 3},
    {"cz", "CZ", true, 3}, {"x", "X", false, 2}, {"z", "Z", false, 2},
    {"swap", "SWAP", true, 3}, {"id", "I", false, 0}}};

struct operation {
    gate kind;
    std::uint32_t first;
    std::optional<std::uint32_t> second{};
    bool enabled = true;
};

struct circuit {
    std::uint32_t qubits;
    std::vector<operation> gates;

    std::expected<void, std::string> validate() const {
        for (const auto& op : gates) {
            auto index = static_cast<std::size_t>(op.kind);
            if (index >= gate_types.size()) return std::unexpected("unknown gate");
            const bool paired = gate_types[index].paired;
            if (op.first >= qubits || paired != op.second.has_value() ||
                (op.second && (*op.second >= qubits || *op.second == op.first))) {
                return std::unexpected("invalid gate targets");
            }
        }
        return {};
    }
};
}
