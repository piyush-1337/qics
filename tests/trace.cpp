import std;
import qics;

int main() {
    qics::benchmark_options options{3, 4, 2, 2, 17, "late"};
    auto trace = qics::make_trace(6, options);
    if (!trace || trace->size() != 3 || trace != qics::make_trace(6, options)) return 1;
    for (const auto& batch : *trace) {
        if (batch.size() != 4) return 1;
        for (const auto& slots : batch) {
            if (slots.size() != 2 || slots[0] == slots[1] ||
                std::ranges::min(slots) < 3 || std::ranges::max(slots) >= 6) return 1;
        }
    }
    options.edits = 4;
    if (qics::make_trace(6, options)) return 1;
    options.period = 0;
    if (qics::make_trace(10, options)) return 1;
}
