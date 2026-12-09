export module qics:edit.cache;
import :stim.tableau;
import :circuit;
import std;

export namespace qics {
using edit_selection = std::optional<std::span<const std::size_t>>;

struct cache_storage {
  std::size_t slots{}, axes{}, tableau_bytes{}, axis_bytes{}, structure_bytes{};
  std::size_t bytes() const noexcept {
    return tableau_bytes + axis_bytes + structure_bytes;
  }
};

struct correction_axis_counts {
  std::size_t at_slot, before_slot;
};

class edit_cache {
  struct storage;
  std::unique_ptr<storage> data;
  edit_cache(const circuit &reference, edit_selection selected);

public:
  static std::expected<std::unique_ptr<edit_cache>, std::string>
  create(const circuit &reference, edit_selection selected = std::nullopt);
  edit_selection selected_slots() const;
  cache_storage storage_usage() const noexcept;
  std::optional<correction_axis_counts>
  count_axes(std::size_t slot) const noexcept;
  bool can_edit(std::size_t slot) const;
  ~edit_cache();
  std::expected<signed_tableau, std::string>
  evaluate(std::span<const std::size_t> toggles = {}) const;
  std::expected<void, std::string> retain(std::size_t slot);
};
} // namespace qics
