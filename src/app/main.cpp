import std;
import qics;

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) {
        std::println(std::cerr, "{}\nusage: qics circuit.qasm | qics circuits.csv circuit-name", qics::project_name());
        return 2;
    }
    try {
        std::ifstream file(argv[1]);
        if (!file) throw std::runtime_error("cannot open circuit");
        qics::compare(argc == 3 ? qics::read_cliffordopt(file, argv[2]) : qics::read_qasm(file));
    } catch (const std::exception& error) {
        std::println(std::cerr, "{}: {}", argv[1], error.what());
        return 1;
    }
}
