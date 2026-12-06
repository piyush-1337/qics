module;
#include <qasmtools/parser/parser.hpp>
module qics;
import std;

namespace qics {
namespace {
using program_ptr = qasmtools::ast::ptr<qasmtools::ast::Program>;

std::expected<program_ptr, std::string> parse_program(std::string_view source) {
    namespace parser = qasmtools::parser;
    using kind = parser::Token::Kind;
    std::string terminated;
    if (!source.ends_with('\n')) {
        terminated = std::string(source) + '\n';
        source = terminated;
    }
    auto stream = std::make_shared<std::ispanstream>(source);
    parser::Lexer lexer(stream);
    std::optional<std::size_t> begin;
    std::size_t end{};
    for (;;) {
        auto start = stream->tellg();
        auto token = lexer.next_token();
        if (token.is(kind::eof)) break;
        if (token.is(kind::error)) return std::unexpected("invalid OpenQASM token");
        if (!token.is(kind::kw_include)) continue;
        auto file = lexer.next_token();
        if (end || !file.is(kind::string) || file.as_string() != "qelib1.inc" ||
            !lexer.next_token().is(kind::semicolon))
            return std::unexpected("only one include of qelib1.inc is supported");
        begin = static_cast<std::size_t>(start);
        end = static_cast<std::size_t>(stream->tellg());
    }
    parser::Preprocessor inputs;
    parser::Parser reader(inputs);
    if (begin) {
        inputs.add_target_stream(std::make_shared<std::ispanstream>(source.substr(end)));
        inputs.add_target_stream(std::make_shared<std::ispanstream>(parser::std_include), "qelib1.inc");
    }
    inputs.add_target_stream(std::make_shared<std::ispanstream>(source.substr(0, begin.value_or(source.size()))));
    return reader.parse();
}
}

std::expected<circuit, std::string> read_qasm(std::string_view source) {
    namespace ast = qasmtools::ast;
    try {
        auto program = parse_program(source);
        if (!program) return std::unexpected(program.error());
        circuit result{};
        std::optional<std::string> reg;
        for (const auto& stmt : (*program)->body()) {
            if (stmt->pos().get_filename() == "qelib1.inc") continue;
            if (auto* decl = dynamic_cast<ast::RegisterDecl*>(stmt.get())) {
                if (reg || !decl->is_quantum() || decl->size() <= 0)
                    return std::unexpected("expected one quantum register");
                reg = decl->id();
                result.qubits = decl->size();
                continue;
            }
            auto* call = dynamic_cast<ast::DeclaredGate*>(stmt.get());
            auto* cnot = dynamic_cast<ast::CNOTGate*>(stmt.get());
            if ((!call && !cnot) || !reg) return std::unexpected("unsupported circuit statement");
            static const std::map<std::string, gate> gates{
                {"s", gate::s}, {"h", gate::h}, {"cx", gate::cx}, {"cz", gate::cz}};
            const auto kind = gates.find(call ? call->name() : "cx");
            if (kind == gates.end()) return std::unexpected("unsupported gate: " + call->name());
            const bool pair = kind->second == gate::cx || kind->second == gate::cz;
            if (call && (call->num_cargs() || call->num_qargs() != (pair ? 2 : 1)))
                return std::unexpected("invalid gate arguments");
            auto index = [&](const ast::VarAccess& arg) -> std::optional<std::uint32_t> {
                if (arg.var() != *reg || !arg.offset() || *arg.offset() < 0 ||
                    static_cast<std::uint32_t>(*arg.offset()) >= result.qubits) return {};
                return *arg.offset();
            };
            auto first = index(call ? call->qarg(0) : cnot->ctrl());
            if (!first) return std::unexpected("expected an indexed qubit");
            operation op{kind->second, *first};
            if (pair) {
                op.second = index(call ? call->qarg(1) : cnot->tgt());
                if (!op.second || op.second == first) return std::unexpected("invalid target qubit");
            }
            result.gates.push_back(op);
        }
        if (!reg) return std::unexpected("missing quantum register");
        return result;
    } catch (const std::exception& failure) {
        return std::unexpected(failure.what());
    }
}
}
