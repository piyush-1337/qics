import cli11;
import std;
import qics;

int main(int argc, char** argv) {
    CLI::App app{qics::project_name()};
    std::string path;
    std::optional<std::string> record;
    app.add_option("file", path, "OpenQASM file or CliffordOpt CSV")->required();
    app.add_option("record", record, "Circuit name in the CSV");
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        return app.exit(error);
    }
    auto input = qics::read_circuit(path, record);
    if (!input) {
        std::println(std::cerr, "{}: {}", path, input.error());
        return 1;
    }
    if (auto result = qics::compare(*input); !result) {
        std::println(std::cerr, "{}", result.error());
        return 1;
    }
}
