import std;
import qics;

int main() {
    using enum qics::reference_action;
    qics::circuit input{4, {}};
    for (unsigned index = 0; index < 64; ++index) {
        switch (index % 3) {
            case 0: input.gates.push_back({qics::gate::h, index % 4}); break;
            case 1: input.gates.push_back({qics::gate::s, index % 4}); break;
            default: input.gates.push_back({qics::gate::cx, index % 4, (index + 1) % 4});
        }
    }
    auto cache = qics::adaptive_cache::create(input);
    if (!cache || cache->prepare(1) != unchanged || cache->prepare(0)) return 1;
    auto retain = [&](std::vector<std::size_t> slots) {
        for (auto slot : slots) input.gates[slot].enabled = !input.gates[slot].enabled;
        return cache->retain(slots) && cache->evaluate() == qics::compile(input);
    };
    if (!retain({63}) || cache->prepare(1) != replay) return 1;
    if (!retain({63, 0, 0}) || cache->prepare(16) != unchanged) return 1;
    if (!retain({0}) || cache->prepare(8) != maintain || cache->evaluate() != qics::compile(input)) return 1;
    std::vector<std::size_t> all(input.gates.size());
    std::iota(all.begin(), all.end(), 0);
    if (!retain(all) || cache->prepare(64) != rebuild || cache->evaluate() != qics::compile(input)) return 1;
    if (!retain({63})) return 1;
    bool caught_up = false;
    for (unsigned batch = 0; batch < 64; ++batch) {
        auto action = cache->prepare(1);
        if (!action || cache->evaluate() != qics::compile(input)) return 1;
        if (*action == maintain) {
            caught_up = true;
            break;
        }
        if (*action != replay) return 1;
    }
    if (!caught_up || cache->prepare(1) != unchanged) return 1;
    std::array<std::size_t, 2> invalid{0, input.gates.size()};
    if (cache->retain(invalid) || cache->evaluate(invalid) || cache->evaluate() != qics::compile(input)) return 1;
}
