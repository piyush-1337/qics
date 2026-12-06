export module qics;
export import :circuit;
export import :stim.tableau;

export namespace qics {
constexpr auto project_name() noexcept {
    return "Quantum Incremental Circuit Simulation";
}
}
