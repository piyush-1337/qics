import std;
import qics;

int main() {
    using enum qics::gate;
    qics::circuit input{2, {{s, 0}, {h, 0}}};
    if (qics::compile(input) != qics::signed_tableau{{"-Y_", "+X_"}, {"+_X", "+_Z"}}) return 1;
    input.gates[0].enabled = false;
    if (qics::compile(input) != qics::signed_tableau{{"+Z_", "+X_"}, {"+_X", "+_Z"}}) return 1;
    return 0;
}
