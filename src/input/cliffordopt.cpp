module;
#include <csv.hpp>
module qics;
import std;

namespace qics {
std::expected<circuit, std::string> read_circuit(const std::filesystem::path& path,
                                                std::optional<std::string_view> record) {
    std::error_code error;
    auto mapped = mio::make_mmap_source(path.string(), error);
    if (error) return std::unexpected(error.message());
    if (mapped.empty()) return std::unexpected("empty circuit file");
    std::string_view contents(mapped.data(), mapped.size());
    if (!record) return read_qasm(contents);
    try {
        std::ispanstream stream(contents);
        csv::CSVFormat format;
        format.no_header().variable_columns(true);
        csv::CSVReader reader(stream, format);
        for (auto& row : reader) {
            if (row.size() != 2) return std::unexpected("expected two CSV fields");
            if (row[0].get<std::string_view>() == *record) {
                return read_qasm(row[1].get<std::string_view>());
            }
        }
        return std::unexpected("circuit not found: " + std::string(*record));
    } catch (const std::runtime_error& failure) {
        return std::unexpected(failure.what());
    }
}
}
