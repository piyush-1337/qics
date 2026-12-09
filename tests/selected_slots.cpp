import std;
import qics;

int main() {
  using enum qics::gate;
  const qics::circuit input{
      3,
      {{h, 0}, {s, 0}, {cx, 0, 2}, {cz, 2, 1}, {x, 2}, {swap, 1, 2}, {s, 1}}};
  const std::array<std::size_t, 4> slots{5, 1, 3, 1};
  auto cache = qics::edit_cache::create(input, slots);
  auto adaptive = qics::adaptive_cache::create(input, slots);
  if (!cache || !adaptive)
    return 1;
  const auto usage = (*cache)->storage_usage();
  const auto first = (*cache)->count_axes(1);
  const auto last = (*cache)->count_axes(5);
  if (!first || first->at_slot != 1 || first->before_slot != 0 || !last ||
      last->at_slot != 3 || last->before_slot != 4 || (*cache)->count_axes(2))
    return 1;
  if (usage.slots != 3 || usage.axes != 7 || !usage.axis_bytes ||
      !usage.tableau_bytes || !usage.structure_bytes ||
      usage.bytes() != adaptive->reference_storage().bytes())
    return 1;
  auto reference = input;
  for (auto keep : slots) {
    for (auto candidate : slots) {
      auto expected = reference;
      expected.gates[candidate].enabled = !expected.gates[candidate].enabled;
      auto oracle = qics::compile(expected);
      if (!oracle || (*cache)->evaluate(std::array{candidate}) != oracle ||
          adaptive->evaluate(std::array{candidate}) != oracle)
        return 1;
    }
    if (!(*cache)->retain(keep) || !adaptive->retain(std::array{keep}) ||
        !adaptive->prepare(8))
      return 1;
    reference.gates[keep].enabled = !reference.gates[keep].enabled;
  }
  const std::array<std::size_t, 2> invalid{1, 2};
  if (adaptive->retain(invalid) || (*cache)->evaluate(invalid) ||
      (*cache)->retain(2))
    return 1;
  if (adaptive->evaluate() != qics::compile(reference))
    return 1;
  auto none = qics::edit_cache::create(input, std::span<const std::size_t>{});
  if (!none || (*none)->evaluate() != qics::compile(input) ||
      (*none)->retain(0))
    return 1;
  const auto empty = (*none)->storage_usage();
  if (empty.slots || empty.axes || empty.axis_bytes ||
      empty.tableau_bytes != usage.tableau_bytes ||
      empty.bytes() >= usage.bytes())
    return 1;
  if ((*cache)->storage_usage().bytes() != usage.bytes())
    return 1;
  if (qics::edit_cache::create(input, std::array<std::size_t, 1>{99}))
    return 1;
  qics::benchmark_options options;
  options.slots = {5, 1, 3};
  auto all = qics::make_trace(7, options);
  options.cache_selected = true;
  if (!all || all != qics::make_trace(7, options))
    return 1;
}
