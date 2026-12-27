// Tests for the machine and the compiler. Run them with test.bat
#include "../src/compiler.h"
#include "../src/machine.h"
#include <cstdio>

static int failures = 0;
static void check(bool ok, const char* what) {
    if (!ok) { failures++; std::printf("FAILED: %s\n", what); }
}

int main() {
    for (int a = 0; a < 16; a++)
        for (int b = 0; b < 16; b++) {
            check(add4(a, b).total == ((a + b) & 15), "adding");
            check(readWires(a, KEEP | b).sum == ((a + b) & 15), "x = x + n");
            check(readWires(a, KEEP | FLIP | b).sum == ((a - b) & 15), "x = x - n");
            check(readWires(a, b).sum == b, "x = n");
        }

    check(toHex(0b00100001) == "21" && toHex(0b10101111) == "AF" && toHex(7) == "07", "hex");
    check(compile("x = x + 1").rows[0].instruction == 0b00100001, "compile +1");
    check(compile("x = x - 3;").rows[0].instruction == 0b00110011, "compile -3");
    check(compile("int x = 12; // hi").rows[0].instruction == 12, "compile int");

    Compiled stairs = compile("int x = 9;\ndo {\n  show(x);\n  x = x - 1;\n} while (x != 0);");
    check(stairs.rows.size() == 4 && stairs.rows[3].line == 5, "stairs rows");
    check(runAll(stairs.instructions()).output == std::vector<int>({9, 8, 7, 6, 5, 4, 3, 2, 1}), "stairs output");
    check(!runAll(stairs.instructions()).forever, "stairs stop");
    check(runAll(compile("x=1\ndo{\nshow(x)\nx+=6\n}while(x!=0)").instructions()).forever, "zigzag forever");

    check(compile("shwo(x)").errorLine == 1, "typo");
    check(compile("x = 16").errorLine == 1, "too big");
    check(compile("x = 99999999999").errorLine == 1, "much too big");
    check(compile("x = x +").errorLine == 1, "missing number");
    check(compile("x = 1\ndo {").errorLine == 2, "open loop");
    check(compile("} while (x != 0)").errorLine == 1, "unopened loop");
    check(compile("").errorLine == 1, "empty");
    // spaces only matter inside a word or a number
    check(compile("x = 1 2").errorLine == 1 && compile("in t x = 4").errorLine == 1, "a space splits a number or a word");
    check(compile("  x=x+1 ;").rows[0].instruction == 33 && compile("int   x=4").rows[0].instruction == 4, "other spaces don't matter");
    check(explainLine("x = 1 2") == "?" && explainLine("int x = 9;") == "put 9 in x", "words for lines with spaces");

    // going past 15 or below 0
    auto endsWith = [](const std::string& text, const std::string& end) {
        return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
    };
    check(endsWith(rollNote(12, 7, "x"), "It landed on 3."), "past 15");
    check(endsWith(rollNote(5, -7, "x"), "It landed on 14."), "below 0");
    check(rollNote(5, 1, "x").empty() && rollNote(15, 0, "x").empty() && rollNote(1, -1, "x").empty(), "didn't go round");
    check(rollNote(15, 1, "four lamps") == "15 + 1 is 16, but four lamps only go up to 15. After 15 they start again at 0, like a clock. They landed on 0.", "lamps go round");

    // instructions in words
    check(describe(33) == "x = x + 1", "says x = x + 1");
    check(describe(JUMP | 1) == "if x isn't 0, go to row 1", "says JUMP");
    check(describe(SHOW | KEEP) == "draw x on the screen", "says SHOW");
    check(describe(SHOW | KEEP | 5) == "x = x + 5, then draw x", "says SHOW with a sum");
    check(describe(FLIP | 4) == "x = 0 - 4", "says FLIP without KEEP");
    check(describe(KEEP) == "x stays the same", "says KEEP with 0");

    // part 4: x goes 5, 10, 5, 6, and one row can go round
    int x = 0;
    for (int job : {5, KEEP | 5, KEEP | FLIP | 5, KEEP | 1}) x = x * 16 + readWires(x & 15, job).sum;
    check(x == 0x5A56, "part 4's jobs");
    check(readWires(10, FLIP | 5).sum == 11, "take away with no old x");
    check(rollNote(15, KEEP | 1) == rollNote(15, 1, "x"), "a row that goes past 15");
    check(rollNote(2, KEEP | FLIP | 5) == rollNote(2, -5, "x"), "a row that goes below 0");
    check(rollNote(15, 5).empty() && rollNote(15, JUMP | 1).empty(), "rows that don't use the old x");

    // part 3, step 2
    int fitsTwo = 0, fitsOne = 0;
    for (Gate gate : {Gate::AND, Gate::OR, Gate::XOR}) {
        bool two = true, one = true;
        for (int a = 0; a < 2; a++)
            for (int b = 0; b < 2; b++) {
                if (runGate(gate, a, b) != (a + b) / 2) two = false;
                if (runGate(gate, a, b) != (a + b) % 2) one = false;
            }
        fitsTwo += two * (gate == Gate::AND ? 1 : 10);
        fitsOne += one * (gate == Gate::XOR ? 1 : 10);
    }
    check(fitsTwo == 1, "only AND fits the lamp worth 2");
    check(fitsOne == 1, "only XOR fits the lamp worth 1");

    // part 2, the XOR drawing: A's top wire goes to B's bottom one
    for (int a = 0; a < 2; a++)
        for (int b = 0; b < 2; b++) {
            int wireA = a, wireB = !b;  // 1 = the wire that starts at the top
            check(runGate(Gate::XOR, a, b) == (wireA == wireB) && runGate(Gate::XOR, a, b) == (a != b), "crossed wires make XOR");
        }

    // part 3, step 3: starts at 5 + 0, one click makes the first carry
    for (const Column& c : add4(5, 0).columns) check(!c.carryOut, "5 + 0 carries nothing");
    check(add4(5, 1).columns[0].carryOut && !add4(5, 1).columns[1].carryOut, "5 + 1 carries once");

    // part 6: take away 43 and only the + leaves 0
    for (char letter : std::string("x=x+1")) check((letter - 43 == 0) == (letter == '+'), "only + leaves 0");

    // part 5: the program at each step, and every first change you could make
    std::vector<int> rows = {9, SHOW | KEEP, KEEP | FLIP | 1};
    check(runAll(rows).output == std::vector<int>({9}) && !runAll(rows).forever, "three rows draw one bar");
    rows.push_back(JUMP | 1);
    const Outcome first = runAll(rows);
    check(first.output.size() == 9 && !first.forever, "four rows draw nine bars");
    rows[0] ^= 4;
    check(runAll(rows).output == std::vector<int>({13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1}), "4 in row 0");
    // stairs challenge
    rows[2] ^= FLIP;
    check(runAll(rows).output == std::vector<int>({13, 14, 15}) && climbs(runAll(rows).output), "stairs go up from 13");
    rows[0] ^= 4;
    check(climbs(runAll(rows).output), "stairs go up from 9");
    rows[0] ^= 4;
    rows[2] ^= FLIP;
    check(!climbs(runAll(rows).output) && !climbs({14, 15}) && !climbs({}) && !climbs({1, 2, 4}), "not stairs going up");
    rows[0] ^= 4;
    int fresh = 0, endless = 0, same = 0, blank = 0;
    for (int row = 0; row < 4; row++)
        for (int bit = 0; bit < 8; bit++) {
            rows[row] ^= 1 << bit;
            Outcome now = runAll(rows);
            if (now.output.empty()) blank++;
            else if (now.forever) endless++;
            else if (now.output == first.output) same++;
            else fresh++;
            rows[row] ^= 1 << bit;
        }
    check(fresh == 19 && endless == 8 && same == 4 && blank == 1, "the 32 first changes");

    // the ending and the editor
    struct Said { const char* line; const char* words; };
    for (Said s : std::vector<Said>{{"int x = 9;", "put 9 in x"}, {"x = 9;", "put 9 in x"}, {"  x = x + 2;", "add 2 to x"}, {"x += 2;", "add 2 to x"},
                                    {"x = x - 1;", "take 1 away from x"}, {"x -= 1;", "take 1 away from x"}, {"show(x);", "draw x on the screen"},
                                    {"do {", "the loop starts here"}, {"} while (x != 0);", "if x isn't 0, loop again"},
                                    {"shwo(x);", "?"}, {"x = 16;", "?"}, {"} while (x != 9);", "?"}, {"", ""}, {"   ", ""}, {"// up", "a note for people"}})
        check(explainLine(s.line) == s.words, s.line);
    for (const char* loop : {"x = 1\ndo {\nx = x + 1\n} while (x != 9);", "while (x != 0) {", "} while (x > 0)"})
        check(compile(loop).error.find("JUMP can only check") == 0, loop);
    check(compile("shwo(x);").error == "I don't know this line. Is a word spelled wrong?", "a typo's message ends once");
    check(compile("x = 16").error.back() == '.' && compile("x = 1\ndo {").error.back() == '.', "other messages end with a full stop");
    check(compile("show(7)").error.find("only thing it can show") != std::string::npos, "show(7)");

    // what counts as a mountain
    using Bars = std::vector<int>;
    check(mountainProblem({1, 5, 1}, false).empty(), "1 5 1");
    check(mountainProblem({1, 3, 5, 3, 1}, false).empty(), "1 3 5 3 1");
    check(mountainProblem({0, 2, 2, 5, 5, 1, 0}, false).empty(), "flat bits and zeros don't matter");
    const Outcome upDown = runAll(compile("int x = 10;\ndo {\nshow(x);\nx += 1;\n} while (x != 0);\nshow(x);\nx = 9;\ndo {\nshow(x);\nx -= 1;\n} while (x != 0);").instructions());
    check(upDown.output.size() == 16 && mountainProblem(upDown.output, upDown.forever).empty(), "an up loop, a 0, then a down loop");
    std::vector<std::string> reasons;
    for (const Bars& bars : {Bars{1, 2, 3}, Bars{3, 2, 1}, Bars{1, 3, 1, 3}, Bars{}, Bars{5, 5}}) reasons.push_back(mountainProblem(bars, false));
    reasons.push_back(mountainProblem({1, 5, 1}, true));
    for (size_t i = 0; i < reasons.size(); i++) {
        check(!reasons[i].empty(), "not a mountain");
        for (size_t j = 0; j < i; j++) check(reasons[i] != reasons[j], "each reason is different");
    }

    // the ending: the first line again, and its carry
    Wires w = readWires(5, compile("x = x + 1").rows[0].instruction);
    check(w.left == 5 && w.right == 1 && w.sum == 6, "5 + 1 is 6");
    check(add4(5, 1).columns[0].carryOut == 1 && add4(5, 1).columns[0].digit == 0, "AND on, XOR off");

    std::printf(failures ? "%d checks failed\n" : "All checks passed\n", failures);
    return failures != 0;
}
