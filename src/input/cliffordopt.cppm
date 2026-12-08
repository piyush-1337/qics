export module qics:input.cliffordopt;
import :circuit;
import std;

export namespace qics {
using circuit_visitor = std::function_ref<std::expected<void, std::string>(std::string_view, circuit)>;
std::expected<void, std::string> visit_circuits(const std::filesystem::path& path, circuit_visitor visit,
    std::size_t first = 1, std::size_t last = std::numeric_limits<std::size_t>::max());
std::expected<circuit, std::string> read_circuit(const std::filesystem::path& path,
    std::optional<std::string_view> record = std::nullopt);
}
