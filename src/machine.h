// A tiny computer. It remembers one 4-bit number, x (0 to 15).
// No web page stuff in here.
#pragma once
#include <array>
#include <string>
#include <vector>

// gates
enum class Gate { AND, OR, XOR };
int runGate(Gate gate, int a, int b);

// the adder, made only of gates
struct ColumnGates {
    Gate digit = Gate::XOR;
    Gate carry = Gate::AND;
};
struct Column { int a, b, carryIn, digit, carryOut; };
struct Sum { std::array<Column, 4> columns; int total; };

Column addColumn(int a, int b, int carryIn, ColumnGates gates = {});
Sum add4(int a, int b, int carryIn = 0, ColumnGates gates = {});

// instructions, 8 switches each
//   JUMP SHOW KEEP FLIP   8 4 2 1
//   \__ what to do ___/   \ number /
const int JUMP = 128, SHOW = 64, KEEP = 32, FLIP = 16;
extern const std::array<std::string, 8> SWITCH_NAMES;

// everything on the wires before the clock ticks
struct Wires {
    int number;
    bool jump, show, keep, flip;
    int left, right;  // what goes into the adder
    int sum;
};
Wires readWires(int x, int instruction);

struct State { int x = 0; int row = 0; };
struct Tick { State next; bool shown; Wires wires; };
Tick tick(State now, const std::vector<int>& program);

// runs the whole program, and gives up if it's never going to stop
struct Outcome { std::vector<int> output; bool forever = false; };
Outcome runAll(const std::vector<int>& program, int maxOutput = 40);

// do the bars go up one at a time?
bool climbs(const std::vector<int>& bars);

// "" if the bars go up, then down, then stop. Otherwise it says what's wrong.
// Bars of height 0 don't count.
std::string mountainProblem(const std::vector<int>& bars, bool forever);

std::string describe(int instruction);  // 33 -> "x = x + 1"

// What to say when a number goes past 15 or below 0, or "" if it didn't.
// `who` is "x" or "four lamps".
std::string rollNote(int before, int change, const std::string& who);
std::string rollNote(int x, int instruction);

std::string toBits(int number, int size);  // 5, 4 -> "0101"
std::string toHex(int number);  // 33 -> "21"
