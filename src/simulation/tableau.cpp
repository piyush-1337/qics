module;
#include "stim_tableau.hpp"
module qics;
import :experiment.timing;
import std;

namespace qics {
namespace detail {
qics_detail::tableau compile_native(const circuit &input) {
  stim::Circuit program;
  if (input.qubits) {
    program.safe_append_u("I", {input.qubits - 1});
  }
  for (const auto &op : input.gates) {
    if (!op.enabled)
      continue;
    const auto name = gate_types[static_cast<std::size_t>(op.kind)].stim;
    if (op.second)
      program.safe_append_u(name, {op.first, *op.second});
    else
      program.safe_append_u(name, {op.first});
  }
  return stim::circuit_to_tableau<64>(program, false, false, false);
}

std::string signed_image(stim::PauliStringRef<64> row) {
  static constexpr auto four_paulis = [] {
    std::array<std::array<char, 4>, 256> table{};
    for (unsigned z = 0; z < 16; ++z) {
      for (unsigned x = 0; x < 16; ++x) {
        for (unsigned bit = 0; bit < 4; ++bit) {
          table[z * 16 + x][bit] =
              "_XZY"[((x >> bit) & 1) + 2 * ((z >> bit) & 1)];
        }
      }
    }
    return table;
  }();
  std::string image;
  image.resize_and_overwrite(row.num_qubits + 1, [&](char *buffer,
                                                     std::size_t) {
    buffer[0] = row.sign ? '-' : '+';
    std::size_t index = 0;
    for (; index + 8 <= row.num_qubits; index += 8) {
      const auto x = row.xs.u8[index / 8];
      const auto z = row.zs.u8[index / 8];
      std::ranges::copy(four_paulis[(z & 15) * 16 + (x & 15)],
                        buffer + 1 + index);
      std::ranges::copy(four_paulis[(z & 240) + (x >> 4)], buffer + 5 + index);
    }
    for (; index < row.num_qubits; ++index) {
      buffer[index + 1] = "_XZY"[row.xs[index] + 2 * row.zs[index]];
    }
    return row.num_qubits + 1;
  });
  return image;
}

signed_tableau images(const qics_detail::tableau &compiled) {
  phase_timer timer(&phase_times::output);
  signed_tableau result;
  result.reserve(compiled.num_qubits);
  for (std::size_t index = 0; index < compiled.num_qubits; ++index) {
    result.emplace_back(signed_image(compiled.xs[index]),
                        signed_image(compiled.zs[index]));
  }
  return result;
}
} // namespace detail

std::expected<signed_tableau, std::string> compile(const circuit &input) {
  if (auto valid = input.validate(); !valid)
    return std::unexpected(valid.error());
  return detail::images(detail::compile_native(input));
}
} // namespace qics
