module;
#include <csv.hpp>
module qics;
import std;

namespace qics {
namespace {
std::expected<mio::mmap_source, std::string> map_input(const std::filesystem::path& path) {
    std::error_code error;
    auto mapped = mio::make_mmap_source(path.string(), error);
    if (error) return std::unexpected(error.message());
    if (mapped.empty()) return std::unexpected("empty circuit file");
    return mapped;
}

template<class Visit>
std::expected<void, std::string> scan_csv(std::string_view contents, Visit&& visit) {
    try {
        std::ispanstream stream(contents);
        csv::CSVFormat format;
        format.no_header().variable_columns(true);
        csv::CSVReader reader(stream, format);
        std::size_t number = 0;
        for (auto& row : reader) {
            ++number;
            if (row.size() != 2) return std::unexpected(std::format("CSV row {}: expected two fields", number));
            const auto name = row[0].get<std::string_view>();
            const auto source = row[1].get<std::string_view>();
            if (number == 1 && name == "name" && source == "compiled") continue;
            auto next = visit(name, source);
            if (!next) return std::unexpected(std::format("{}: {}", name, next.error()));
            if (!*next) break;
        }
        return {};
    } catch (const std::runtime_error& failure) {
        return std::unexpected(failure.what());
    }
}
}

std::expected<circuit, std::string> read_circuit(const std::filesystem::path& path,
                                                std::optional<std::string_view> record) {
    auto mapped = map_input(path);
    if (!mapped) return std::unexpected(mapped.error());
    const std::string_view contents(mapped->data(), mapped->size());
    if (!record) return read_qasm(contents);
    std::expected<circuit, std::string> found = std::unexpected("circuit not found: " + std::string(*record));
    auto result = scan_csv(contents, [&](std::string_view name, std::string_view source) -> std::expected<bool, std::string> {
        if (name != *record) return true;
        found = read_qasm(source);
        if (!found) return std::unexpected(found.error());
        return false;
    });
    if (!result) return std::unexpected(result.error());
    return found;
}

std::expected<void, std::string> visit_circuits(const std::filesystem::path& path, circuit_visitor visit) {
    auto mapped = map_input(path);
    if (!mapped) return std::unexpected(mapped.error());
    return scan_csv(std::string_view(mapped->data(), mapped->size()),
        [&](std::string_view name, std::string_view source) -> std::expected<bool, std::string> {
            auto input = read_qasm(source);
            if (!input) return std::unexpected(input.error());
            if (auto result = visit(name, std::move(*input)); !result) return std::unexpected(result.error());
            return true;
        });
}
}
