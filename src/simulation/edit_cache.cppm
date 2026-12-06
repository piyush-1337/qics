export module qics:edit.cache;
import :stim.tableau;
import :circuit;
import std;

export namespace qics {
class edit_cache {
    struct storage;
    std::unique_ptr<storage> data;
    explicit edit_cache(const circuit& reference);
public:
    static std::expected<std::unique_ptr<edit_cache>, std::string> create(const circuit& reference);
    ~edit_cache();
    std::expected<signed_tableau, std::string> evaluate(std::span<const std::size_t> toggles = {}) const;
    std::expected<void, std::string> retain(std::size_t slot);
};
}
