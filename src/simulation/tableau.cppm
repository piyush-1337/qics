export module qics:stim.tableau;
import :circuit;
import std;

export namespace qics {
struct generator_images {
    std::string x;
    std::string z;
    bool operator==(const generator_images&) const = default;
};

using signed_tableau = std::vector<generator_images>;
std::expected<signed_tableau, std::string> compile(const circuit& input);
}
