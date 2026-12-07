import std;
import qics;

bool check(const qics::edit_cache& cache, qics::circuit expected, std::vector<std::size_t> slots) {
    for (auto slot : slots) expected.gates[slot].enabled = !expected.gates[slot].enabled;
    if (cache.evaluate(slots) == qics::compile(expected)) return true;
    std::println(std::cerr, "incorrect tableau for slots {}", slots);
    return false;
}

bool check_walk(qics::circuit input, std::mt19937& random) {
    auto created = qics::edit_cache::create(input);
    if (!created) return false;
    auto& cache = **created;
    const auto count = input.gates.size();
    for (int round = 0; round < 12; ++round) {
        if (!check(cache, input, {})) return false;
        for (std::size_t slot = 0; slot < count; ++slot) {
            if (!check(cache, input, {slot}) ||
                !check(cache, input, {random() % count, slot, random() % count})) return false;
        }
        if (!count) break;
        const auto keep = random() % count;
        if (!cache.retain(keep)) return false;
        input.gates[keep].enabled = !input.gates[keep].enabled;
    }
    if (cache.retain(count)) return false;
    return check(cache, input, {});
}

int main() {
    using enum qics::gate;
    std::mt19937 random(2501);
    if (!check_walk({0, {}}, random)) return 1;
    if (!check_walk({66, {{h, 65}, {s, 65}, {cx, 65, 0}, {cz, 0, 64}}}, random)) return 1;
    for (int sample = 0; sample < 30; ++sample) {
        qics::circuit input{5, {}};
        for (int slot = 0; slot < 16; ++slot) {
            auto kind = static_cast<qics::gate>(random() % qics::gate_types.size());
            auto first = static_cast<std::uint32_t>(random() % input.qubits);
            qics::operation op{kind, first};
            if (qics::gate_types[static_cast<std::size_t>(kind)].paired)
                op.second = (first + 1 + random() % 4) % input.qubits;
            op.enabled = random() % 3 != 0;
            input.gates.push_back(op);
        }
        if (!check_walk(input, random)) return 1;
    }
}
