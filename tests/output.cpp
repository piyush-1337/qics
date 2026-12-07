#include <cstdint>
#include "stim/util_top/circuit_vs_tableau.h"

import std;
import qics;

int main() {
    std::mt19937 random(562);
    for (std::uint32_t width : {1, 2, 15, 16, 63, 64, 65, 129}) {
        qics::circuit input{width, {}};
        stim::Circuit oracle;
        oracle.safe_append_u("I", {width - 1});
        for (unsigned index = 0; index < 6 * width; ++index) {
            auto first = static_cast<std::uint32_t>(random() % width);
            auto kind = random() % (width == 1 ? 2 : 4);
            if (kind < 2) {
                input.gates.push_back({kind ? qics::gate::s : qics::gate::h, first});
                oracle.safe_append_u(kind ? "S" : "H", {first});
            } else {
                auto second = static_cast<std::uint32_t>((first + 1 + random() % (width - 1)) % width);
                input.gates.push_back({kind == 2 ? qics::gate::cx : qics::gate::cz, first, second});
                oracle.safe_append_u(kind == 2 ? "CX" : "CZ", {first, second});
            }
        }
        auto result = qics::compile(input);
        auto expected = stim::circuit_to_tableau<64>(oracle, false, false, false);
        if (!result || result->size() != width) return 1;
        for (std::uint32_t index = 0; index < width; ++index) {
            if ((*result)[index].x != expected.xs[index].str() ||
                (*result)[index].z != expected.zs[index].str()) return 1;
        }
    }
}
