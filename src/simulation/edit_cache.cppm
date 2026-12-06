export module qics:edit.cache;
import :stim.tableau;
import :circuit;
import std;

export namespace qics {
class edit_cache {
    struct storage;
    std::unique_ptr<storage> data;
public:
    explicit edit_cache(const circuit& reference);
    ~edit_cache();
    signed_tableau evaluate(std::span<const std::size_t> toggles = {}) const;
    void retain(std::size_t slot);
};
}
