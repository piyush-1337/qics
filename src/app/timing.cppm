module qics:experiment.timing;
import std;

namespace qics::detail {
using clock = std::chrono::steady_clock;

struct phase_times {
  std::array<std::size_t, 4> actions{};
  std::size_t bypassed{};
  clock::duration setup{};
  clock::duration variants{};
  clock::duration batch_wall{};
  clock::duration output{};
  clock::duration maintenance{};
};

inline thread_local phase_times *active_profile = nullptr;

class profile_scope {
  phase_times *previous;

public:
  explicit profile_scope(phase_times &times)
      : previous(std::exchange(active_profile, &times)) {}
  profile_scope(const profile_scope &) = delete;
  ~profile_scope() { active_profile = previous; }
};

class phase_timer {
  clock::duration phase_times::*phase;
  clock::time_point start;

public:
  explicit phase_timer(clock::duration phase_times::*field) : phase(field) {
    if (active_profile)
      start = clock::now();
  }
  phase_timer(const phase_timer &) = delete;
  ~phase_timer() {
    if (active_profile)
      active_profile->*phase += clock::now() - start;
  }
};
} // namespace qics::detail
