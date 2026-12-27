#include "machine.h"
#include <set>

const std::array<std::string, 8> SWITCH_NAMES = {"JUMP", "SHOW", "KEEP", "FLIP", "8", "4", "2", "1"};

int runGate(Gate gate, int a, int b) {
    switch (gate) {
        case Gate::AND: return a & b;
        case Gate::OR:  return a | b;
        case Gate::XOR: return a ^ b;
    }
    return 0;
}

Column addColumn(int a, int b, int carryIn, ColumnGates gates) {
    int half = runGate(gates.digit, a, b);
    int digit = runGate(gates.digit, half, carryIn);
    int carryOut = runGate(gates.carry, a, b) | runGate(gates.carry, half, carryIn);
    return {a, b, carryIn, digit, carryOut};
}

// each column passes its carry to the next one
Sum add4(int a, int b, int carryIn, ColumnGates gates) {
    Sum sum{};
    int carry = carryIn;
    for (int i = 0; i < 4; i++) {
        Column column = addColumn((a >> i) & 1, (b >> i) & 1, carry, gates);
        sum.columns[i] = column;
        sum.total |= column.digit << i;
        carry = column.carryOut;
    }
    return sum;
}

Wires readWires(int x, int instruction) {
    Wires w{};
    w.number = instruction & 15;
    w.jump = instruction & JUMP;
    w.show = instruction & SHOW;
    w.keep = instruction & KEEP;
    w.flip = instruction & FLIP;

    w.left = w.keep ? x : 0;
    w.right = w.flip ? w.number ^ 15 : w.number;  // swap every 0 and 1
    w.sum = add4(w.left, w.right, w.flip).total;  // and add 1, so it subtracts
    return w;
}

Tick tick(State now, const std::vector<int>& program) {
    Wires w = readWires(now.x, program[now.row]);
    State next;
    next.x = w.jump ? now.x : w.sum;  // a jump leaves x alone
    next.row = (w.jump && next.x != 0) ? w.number : now.row + 1;
    return {next, w.show, w};
}

Outcome runAll(const std::vector<int>& program, int maxOutput) {
    Outcome outcome;
    std::set<int> seen;
    State state;
    int steps = 0;

    while (state.row < (int)program.size()) {
        // same row and same x as before, so it's stuck in a loop
        if (!seen.insert(state.row * 16 + state.x).second) outcome.forever = true;
        if (outcome.forever && ((int)outcome.output.size() >= maxOutput || steps > 400)) break;

        Tick t = tick(state, program);
        if (t.shown && (int)outcome.output.size() < maxOutput) outcome.output.push_back(t.next.x);
        state = t.next;
        steps++;
    }
    return outcome;
}

bool climbs(const std::vector<int>& bars) {
    if (bars.size() < 3) return false;  // from 13 you only get 3 bars before it goes back to 0
    for (size_t i = 1; i < bars.size(); i++)
        if (bars[i] != bars[i - 1] + 1) return false;
    return true;
}

std::string mountainProblem(const std::vector<int>& bars, bool forever) {
    if (forever) return "It never stops.";
    if (bars.empty()) return "Nothing got drawn. Use show(x);";

    bool up = false, down = false;
    int before = 0;  // last bar that wasn't 0
    for (int bar : bars) {
        if (bar == 0) continue;
        if (before && bar > before) {
            if (down) return "It goes back up after coming down, so that's two.";
            up = true;
        }
        if (before && bar < before) down = true;
        before = bar;
    }
    if (up && down) return "";
    if (up) return "It goes up, but it never comes back down.";
    if (down) return "It only goes down. Start low and climb first.";
    return "It's flat. Make x bigger, then smaller.";
}

std::string describe(int instruction) {
    Wires w = readWires(0, instruction);
    std::string n = std::to_string(w.number);

    if (w.jump) return std::string(w.show ? "draw x, then " : "") + "if x isn't 0, go to row " + n;
    if (w.keep && w.number == 0) return w.show ? "draw x on the screen" : "x stays the same";

    std::string text;
    if (w.keep) text = std::string("x = x ") + (w.flip ? "-" : "+") + " " + n;
    else text = std::string("x = ") + (w.flip && w.number ? "0 - " : "") + n;
    return text + (w.show ? ", then draw x" : "");
}

std::string rollNote(int before, int change, const std::string& who) {
    int answer = before + change;
    if (answer >= 0 && answer <= 15) return "";

    bool one = who == "x";  // is or are
    std::string landed = std::string(one ? " It" : " They") + " landed on " + std::to_string(answer & 15) + ".";
    std::string sum = std::to_string(before) + (change < 0 ? " - " : " + ") + std::to_string(change < 0 ? -change : change);
    if (answer > 15)
        return sum + " is " + std::to_string(answer) + ", but " + who + " only " + (one ? "goes" : "go") + " up to 15. After 15 " +
               (one ? "it starts" : "they start") + " again at 0, like a clock." + landed;
    return sum + " is below 0, and " + who + " can't do that. Before 0 " + (one ? "it goes" : "they go") +
           " back to 15, like a clock going backwards." + landed;
}

std::string rollNote(int x, int instruction) {
    Wires w = readWires(x, instruction);
    return w.jump ? "" : rollNote(w.left, w.flip ? -w.number : w.number, "x");
}

std::string toBits(int number, int size) {
    std::string bits;
    for (int i = size - 1; i >= 0; i--) bits += ((number >> i) & 1) ? '1' : '0';
    return bits;
}

// one hex digit for every 4 switches
std::string toHex(int number) {
    const char* DIGITS = "0123456789ABCDEF";
    return {DIGITS[(number >> 4) & 15], DIGITS[number & 15]};
}
