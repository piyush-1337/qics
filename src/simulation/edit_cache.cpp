module;
#include "stim_tableau.hpp"
module qics;
import std;

namespace qics {
namespace detail {
qics_detail::tableau compile_native(const circuit&);
signed_tableau images(const qics_detail::tableau&);
}

namespace {
using qics_detail::pauli;
using qics_detail::tableau;
using correction = std::vector<pauli>;

void invert(correction& turns) {
    std::ranges::reverse(turns);
    for (auto& axis : turns) axis.sign = !axis.sign;
}

void rotate(stim::PauliStringRef<64> row, const correction& turns) {
    for (const auto& axis : turns) {
        if (row.commutes(axis)) continue;
        const auto phase = row.inplace_right_mul_returning_log_i_scalar(axis);
        row.sign ^= phase == 1;
    }
}

void apply_to(tableau& result, const correction& turns) {
    for (std::size_t index = 0; index < result.num_qubits; ++index) {
        rotate(result.xs[index], turns);
        rotate(result.zs[index], turns);
    }
}

correction make_toggle(const operation& op, tableau& suffix) {
    const auto first = op.first;
    correction turns;
    switch (op.kind) {
        case gate::id: break;
        case gate::x:
            turns = {suffix.xs[first], suffix.xs[first]};
            if (op.enabled) suffix.prepend_X(first);
            break;
        case gate::z:
            turns = {suffix.zs[first], suffix.zs[first]};
            if (op.enabled) suffix.prepend_Z(first);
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
            turns = {std::move(both_x), std::move(both_y), std::move(both_z)};
            if (op.enabled) suffix.prepend_SWAP(first, second);
            break;
        }
        case gate::s:
            turns = {suffix.zs[first]};
            if (op.enabled) suffix.prepend_SQRT_Z(first);
            break;
        case gate::h:
            turns = {suffix.zs[first], suffix.xs[first], suffix.zs[first]};
            if (op.enabled) suffix.prepend_H_XZ(first);
            break;
        case gate::cx:
        case gate::cz: {
            const auto second = *op.second;
            turns = {suffix.zs[first], op.kind == gate::cx ? suffix.xs[second] : suffix.zs[second]};
            pauli joint = turns.front();
            joint.ref() *= turns.back();
            joint.sign = !joint.sign;
            turns.push_back(std::move(joint));
            if (op.enabled && op.kind == gate::cx) suffix.prepend_ZCX(first, second);
            if (op.enabled && op.kind == gate::cz) suffix.prepend_ZCZ(first, second);
            break;
        }
    }
    if (op.enabled) invert(turns);
    return turns;
}
}

struct edit_cache::storage {
    tableau current;
    std::vector<correction> toggles;

    explicit storage(const circuit& input)
        : current(detail::compile_native(input)), toggles(input.gates.size()) {
        auto suffix = tableau::identity(input.qubits);
        for (auto end = toggles.size(); end > 0; --end) {
            toggles[end - 1] = make_toggle(input.gates[end - 1], suffix);
        }
    }
};

edit_cache::edit_cache(const circuit& reference) : data(std::make_unique<storage>(reference)) {}
edit_cache::~edit_cache() = default;

std::expected<std::unique_ptr<edit_cache>, std::string> edit_cache::create(const circuit& reference) {
    if (auto valid = reference.validate(); !valid) return std::unexpected(valid.error());
    return std::unique_ptr<edit_cache>(new edit_cache(reference));
}

std::expected<signed_tableau, std::string> edit_cache::evaluate(std::span<const std::size_t> toggles) const {
    std::vector<std::size_t> slots(toggles.begin(), toggles.end());
    std::ranges::sort(slots);
    auto result = data->current;
    for (std::size_t begin = 0; begin < slots.size();) {
        const auto slot = slots[begin];
        if (slot >= data->toggles.size()) return std::unexpected("gate slot out of range");
        const auto& turns = data->toggles[slot];
        auto end = begin + 1;
        while (end < slots.size() && slots[end] == slot) ++end;
        if ((end - begin) % 2) apply_to(result, turns);
        begin = end;
    }
    return detail::images(result);
}

std::expected<void, std::string> edit_cache::retain(std::size_t slot) {
    if (slot >= data->toggles.size()) return std::unexpected("gate slot out of range");
    auto& accepted = data->toggles[slot];
    apply_to(data->current, accepted);
    for (std::size_t index = 0; index < slot; ++index) {
        for (auto& axis : data->toggles[index]) rotate(axis, accepted);
    }
    invert(accepted);
    return {};
}
}
