module;
#include "stim_tableau.hpp"
module qics;
import std;

namespace qics {
namespace detail {
qics_detail::tableau compile_native(const circuit &);
signed_tableau images(const qics_detail::tableau &);
} // namespace detail

namespace {
using qics_detail::pauli;
using qics_detail::tableau;

void invert(std::span<pauli> turns) {
  std::ranges::reverse(turns);
  for (auto &axis : turns)
    axis.sign = !axis.sign;
}

void rotate(stim::PauliStringRef<64> row, std::span<const pauli> turns) {
  for (const auto &axis : turns) {
    if (row.commutes(axis))
      continue;
    const auto phase = row.inplace_right_mul_returning_log_i_scalar(axis);
    row.sign ^= phase == 1;
  }
}

void apply_to(tableau &result, std::span<const pauli> turns) {
  for (std::size_t index = 0; index < result.num_qubits; ++index) {
    rotate(result.xs[index], turns);
    rotate(result.zs[index], turns);
  }
}

void prepend(const operation &op, tableau &suffix) {
  switch (op.kind) {
  case gate::id:
    break;
  case gate::x:
    suffix.prepend_X(op.first);
    break;
  case gate::z:
    suffix.prepend_Z(op.first);
    break;
  case gate::s:
    suffix.prepend_SQRT_Z(op.first);
    break;
  case gate::h:
    suffix.prepend_H_XZ(op.first);
    break;
  case gate::swap:
    suffix.prepend_SWAP(op.first, *op.second);
    break;
  case gate::cx:
    suffix.prepend_ZCX(op.first, *op.second);
    break;
  case gate::cz:
    suffix.prepend_ZCZ(op.first, *op.second);
    break;
  }
}

void append_toggle(std::vector<pauli> &axes, const operation &op,
                   const tableau &suffix) {
  const auto first = op.first;
  const auto begin = axes.size();
  switch (op.kind) {
  case gate::id:
    break;
  case gate::x:
    axes.emplace_back(suffix.xs[first]);
    axes.emplace_back(suffix.xs[first]);
    break;
  case gate::z:
    axes.emplace_back(suffix.zs[first]);
    axes.emplace_back(suffix.zs[first]);
    break;
  case gate::swap: {
    const auto second = *op.second;
    pauli both_x = suffix.xs[first];
    both_x.ref() *= suffix.xs[second];
    pauli both_z = suffix.zs[first];
    both_z.ref() *= suffix.zs[second];
    pauli both_y = both_x;
    both_y.ref() *= both_z;
    both_y.sign = !both_y.sign;
    axes.push_back(std::move(both_x));
    axes.push_back(std::move(both_y));
    axes.push_back(std::move(both_z));
    break;
  }
  case gate::s:
    axes.emplace_back(suffix.zs[first]);
    break;
  case gate::h:
    axes.emplace_back(suffix.zs[first]);
    axes.emplace_back(suffix.xs[first]);
    axes.emplace_back(suffix.zs[first]);
    break;
  case gate::cx:
  case gate::cz: {
    const auto second = *op.second;
    axes.emplace_back(suffix.zs[first]);
    axes.emplace_back(op.kind == gate::cx ? suffix.xs[second]
                                          : suffix.zs[second]);
    pauli joint = axes[begin];
    joint.ref() *= axes.back();
    joint.sign = !joint.sign;
    axes.push_back(std::move(joint));
    break;
  }
  }
  if (op.enabled)
    invert(std::span(axes).subspan(begin));
}
} // namespace

struct edit_cache::storage {
  tableau current;
  std::optional<std::vector<std::size_t>> selected;
  std::vector<pauli> axes;
  // The suffix sweep appends corrections from the last editable slot to the
  // first.
  std::vector<std::size_t> offsets;

  storage(const circuit &input, edit_selection sites)
      : current(detail::compile_native(input)) {
    if (sites) {
      selected.emplace(sites->begin(), sites->end());
      std::ranges::sort(*selected);
      selected->erase(std::ranges::unique(*selected).begin(), selected->end());
    }
    const auto count = selected ? selected->size() : input.gates.size();
    offsets.reserve(count + 1);
    offsets.push_back(0);
    if (!count)
      return;
    std::size_t axis_count = 0;
    for (std::size_t index = 0; index < count; ++index) {
      const auto &op = input.gates[selected ? (*selected)[index] : index];
      axis_count += gate_types[static_cast<std::size_t>(op.kind)].turns;
    }
    axes.reserve(axis_count);
    auto suffix = tableau::identity(input.qubits);
    auto remaining = count;
    for (auto end = input.gates.size(); remaining; --end) {
      auto slot = end - 1;
      const auto &op = input.gates[slot];
      if (!selected || (*selected)[remaining - 1] == slot) {
        append_toggle(axes, op, suffix);
        offsets.push_back(axes.size());
        --remaining;
      }
      if (remaining && op.enabled)
        prepend(op, suffix);
    }
  }

  std::optional<std::size_t> index(std::size_t slot) const {
    if (!selected) {
      auto slots = offsets.size() - 1;
      return slot < slots ? std::optional{slots - 1 - slot} : std::nullopt;
    }
    auto found = std::ranges::lower_bound(*selected, slot);
    if (found == selected->end() || *found != slot)
      return {};
    return static_cast<std::size_t>(selected->end() - found - 1);
  }

  std::span<pauli> correction(std::size_t index) {
    return std::span(axes).subspan(offsets[index],
                                   offsets[index + 1] - offsets[index]);
  }
};

edit_cache::edit_cache(const circuit &reference, edit_selection selected)
    : data(std::make_unique<storage>(reference, selected)) {}
edit_cache::~edit_cache() = default;

std::expected<std::unique_ptr<edit_cache>, std::string>
edit_cache::create(const circuit &reference, edit_selection selected) {
  if (auto valid = reference.validate(); !valid)
    return std::unexpected(valid.error());
  if (selected && std::ranges::any_of(*selected, [&](auto slot) {
        return slot >= reference.gates.size();
      }))
    return std::unexpected("selected gate slot out of range");
  return std::unique_ptr<edit_cache>(new edit_cache(reference, selected));
}

edit_selection edit_cache::selected_slots() const {
  if (data->selected)
    return std::span<const std::size_t>(*data->selected);
  return {};
}

cache_storage edit_cache::storage_usage() const noexcept {
  cache_storage usage;
  auto half_bytes = [](const auto &half) {
    return half.xt.data.num_u8_padded() + half.zt.data.num_u8_padded() +
           half.signs.num_u8_padded();
  };
  usage.slots = data->offsets.size() - 1;
  usage.axes = data->axes.size();
  usage.tableau_bytes =
      half_bytes(data->current.xs) + half_bytes(data->current.zs);
  usage.structure_bytes = sizeof(*this) + sizeof(storage) +
                          data->offsets.capacity() * sizeof(std::size_t) +
                          data->axes.capacity() * sizeof(pauli);
  if (data->selected)
    usage.structure_bytes += data->selected->capacity() * sizeof(std::size_t);
  for (const auto &axis : data->axes)
    usage.axis_bytes += axis.xs.num_u8_padded() + axis.zs.num_u8_padded();
  return usage;
}

bool edit_cache::can_edit(std::size_t slot) const {
  return data->index(slot).has_value();
}

std::optional<correction_axis_counts>
edit_cache::count_axes(std::size_t slot) const noexcept {
  auto position = data->index(slot);
  if (!position)
    return {};
  const auto end = data->offsets[*position + 1];
  return correction_axis_counts{end - data->offsets[*position],
                                data->axes.size() - end};
}

std::expected<signed_tableau, std::string>
edit_cache::evaluate(std::span<const std::size_t> toggles) const {
  std::vector<std::size_t> slots(toggles.begin(), toggles.end());
  std::ranges::sort(slots);
  auto result = data->current;
  for (std::size_t begin = 0; begin < slots.size();) {
    const auto slot = slots[begin];
    auto index = data->index(slot);
    if (!index)
      return std::unexpected("gate slot is not editable");
    auto end = begin + 1;
    while (end < slots.size() && slots[end] == slot)
      ++end;
    if ((end - begin) % 2)
      apply_to(result, data->correction(*index));
    begin = end;
  }
  return detail::images(result);
}

std::expected<void, std::string> edit_cache::retain(std::size_t slot) {
  auto position = data->index(slot);
  if (!position)
    return std::unexpected("gate slot is not editable");
  auto accepted = data->correction(*position);
  apply_to(data->current, accepted);
  for (auto &axis : std::span(data->axes).subspan(data->offsets[*position + 1]))
    rotate(axis, accepted);
  invert(accepted);
  return {};
}
} // namespace qics
