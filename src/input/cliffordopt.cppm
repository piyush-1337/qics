export module qics:input.cliffordopt;
import :circuit;
import :input.qasm;
import std;

namespace qics {
namespace {
std::string read_field(std::istream& file) {
    std::string value;
    if (file.peek() == '"') {
        file.get();
        for (char next; file.get(next);) {
            if (next != '"') {
                value += next;
            } else if (file.peek() == '"') {
                file.get();
                value += '"';
            } else {
                return value;
            }
        }
        throw std::invalid_argument("unterminated quoted CSV field");
    }
    for (auto next = file.peek(); next != std::char_traits<char>::eof() &&
         next != ',' && next != '\n' && next != '\r'; next = file.peek()) {
        value += static_cast<char>(file.get());
    }
    return value;
}
}

export circuit read_cliffordopt(std::istream& file, std::string_view name) {
    while (file.peek() != std::char_traits<char>::eof()) {
        auto id = read_field(file);
        if (file.get() != ',') throw std::invalid_argument("expected circuit name and QASM");
        auto source = read_field(file);
        if (file.peek() == '\r') file.get();
        if (file.peek() != std::char_traits<char>::eof() && file.get() != '\n') {
            throw std::invalid_argument("expected end of CSV record");
        }
        if (id == name) {
            std::istringstream qasm(std::move(source));
            return read_qasm(qasm);
        }
    }
    throw std::invalid_argument("circuit not found: " + std::string(name));
}
}
