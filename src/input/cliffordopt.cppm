export module qics:input.cliffordopt;
import :circuit;
import std;

export namespace qics {
std::expected<circuit, std::string> read_circuit(const std::filesystem::path& path,
    std::optional<std::string_view> record = std::nullopt);
}
