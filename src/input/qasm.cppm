export module qics:input.qasm;
import :circuit;
import std;

export namespace qics {
std::expected<circuit, std::string> read_qasm(std::string_view source);
}
