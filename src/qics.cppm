export module qics;
export import :circuit;
export import :stim.tableau;
export import :edit.cache;
export import :edit.adaptive;
export import :input.qasm;
export import :input.cliffordopt;
export import :experiment.comparison;
export import :experiment.trace;
export import :experiment.verify;

export namespace qics {
constexpr auto project_name() noexcept {
    return "Quantum Incremental Circuit Simulation";
}
}
