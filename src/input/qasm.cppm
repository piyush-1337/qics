export module qics:input.qasm;
import :circuit;
import std;

export namespace qics {
circuit read_qasm(std::istream& source) {
    static const std::regex declaration(R"(qreg\s+q\[(\d+)\];)");
    static const std::regex single(R"((h|s)\s+q\[(\d+)\];)");
    static const std::regex pair(R"((cx|cz)\s+q\[(\d+)\],\s*q\[(\d+)\];)");
    auto number = [](const std::ssub_match& field) {
        const auto text = field.str();
        std::uint32_t value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        if (result.ec != std::errc{}) throw std::invalid_argument("qubit index out of range");
        return value;
    };
    circuit input{};
    bool declared = false;
    for (std::string line; std::getline(source, line);) {
        auto begin = line.find_first_not_of(" \t\r");
        if (begin == std::string::npos) continue;
        line = line.substr(begin, line.find_last_not_of(" \t\r") - begin + 1);
        if (line == "OPENQASM 2.0;" || line == "include \"qelib1.inc\";") continue;
        std::smatch fields;
        if (!declared && std::regex_match(line, fields, declaration)) {
            input.qubits = number(fields[1]);
            declared = true;
        } else if (declared && std::regex_match(line, fields, single)) {
            input.gates.push_back({fields[1] == "h" ? gate::h : gate::s, number(fields[2])});
        } else if (declared && std::regex_match(line, fields, pair)) {
            input.gates.push_back({fields[1] == "cx" ? gate::cx : gate::cz, number(fields[2]), number(fields[3])});
        } else {
            throw std::invalid_argument("unsupported circuit statement: " + line);
        }
    }
    if (!declared) throw std::invalid_argument("missing quantum register");
    input.validate();
    return input;
}
}
