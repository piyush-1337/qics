import std;
import qics;

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    auto input = qics::read_circuit(argv[1], "example");
    if (!input || input->qubits != 2 || input->gates.size() != 2) return 1;
    if (input->gates[1].kind != qics::gate::cx || input->gates[1].first != 1 ||
        input->gates[1].second != 0) return 1;
    if (qics::read_circuit(argv[1], "absent") || qics::read_circuit("no-such-qics-file")) return 1;
    if (qics::read_qasm("OPENQASM 2.0; include \"missing.inc\"; qreg q[1];")) return 1;
    if (qics::read_qasm("OPENQASM 2.0; include \"unfinished")) return 1;
    if (qics::read_qasm("OPENQASM 2.0; include \"qelib1.inc\"; qreg q[1]; t q[0];")) return 1;
    qics::circuit invalid{1, {{qics::gate::cx, 0, 0}}};
    auto extra = qics::read_qasm("OPENQASM 2.0; include \"qelib1.inc\"; qreg q[2]; id q[0]; x q[1]; z q[0]; swap q[0],q[1];");
    if (!extra || extra->gates.size() != 4 || extra->gates.back().kind != qics::gate::swap) return 1;
    if (qics::compile(invalid) || qics::edit_cache::create(invalid)) return 1;
}
