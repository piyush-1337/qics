module;
#include "stim_tableau.hpp"
module qics;
import :experiment.timing;
import std;

namespace qics {
namespace detail {
qics_detail::tableau compile_native(const circuit& input) {
    stim::Circuit program;
    if (input.qubits) {
        program.safe_append_u("I", {input.qubits - 1});
    }
    for (const auto& op : input.gates) {
        if (!op.enabled) continue;
        switch (op.kind) {
            case gate::h: program.safe_append_u("H", {op.first}); break;
            case gate::s: program.safe_append_u("S", {op.first}); break;
            case gate::cx: program.safe_append_u("CX", {op.first, *op.second}); break;
            case gate::cz: program.safe_append_u("CZ", {op.first, *op.second}); break;
        }
    }
    return stim::circuit_to_tableau<64>(program, false, false, false);
}

std::string signed_image(stim::PauliStringRef<64> row) {
    std::string image;
    image.resize_and_overwrite(row.num_qubits + 1, [&](char* buffer, std::size_t) {
        buffer[0] = row.sign ? '-' : '+';
        for (std::size_t index = 0; index < row.num_qubits; ++index) {
            buffer[index + 1] = "_XZY"[row.xs[index] + 2 * row.zs[index]];
        }
        return row.num_qubits + 1;
    });
    return image;
}

signed_tableau images(const qics_detail::tableau& compiled) {
    phase_timer timer(&phase_times::output);
    signed_tableau result;
    result.reserve(compiled.num_qubits);
    for (std::size_t index = 0; index < compiled.num_qubits; ++index) {
        result.emplace_back(signed_image(compiled.xs[index]), signed_image(compiled.zs[index]));
    }
    return result;
}
}

std::expected<signed_tableau, std::string> compile(const circuit& input) {
    if (auto valid = input.validate(); !valid) return std::unexpected(valid.error());
    return detail::images(detail::compile_native(input));
}
}
