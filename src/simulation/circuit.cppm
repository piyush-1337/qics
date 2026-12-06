export module qics:circuit;
import std;

export namespace qics {
enum class gate { h, s, cx, cz };

struct operation {
    gate kind;
    std::uint32_t first;
    std::optional<std::uint32_t> second{};
    bool enabled = true;
};

struct circuit {
    std::uint32_t qubits;
    std::vector<operation> gates;

    void validate() const {
        for (const auto& op : gates) {
            const bool paired = op.kind == gate::cx || op.kind == gate::cz;
            if (op.first >= qubits || paired != op.second.has_value() ||
                (op.second && (*op.second >= qubits || *op.second == op.first))) {
                throw std::invalid_argument("invalid gate targets");
            }
        }
    }
};
}
