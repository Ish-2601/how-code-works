// Part 4: tell the adder what to do, with switches
//   1. put 5 into x
//   2. add 5 (KEEP)
//   3. take 5 away (FLIP)
//   4. copy the compiler's strip for x = x + 1
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <emscripten.h>

using std::string;
using std::to_string;

static const int STRIP = KEEP | 1;  // x = x + 1, same as part 0

static int x = 0;
static int instruction = 0;
static int job = 1;  // 5 = all done, free play
static string said, trouble;  // what just happened, and what's wrong with the switches
static string aside;  // for when they press a locked switch
static int ringed = 0;  // switches with a red ring, as bits
static bool arrived = false;  // something new is on the board

// The x that's on the board. After a Save the finished sum stays there, with
// "x was" as its label. Touching a switch starts the next sum.
static int boardX = 0;
static double savedAt = 0;

static int wanted() {
    if (job == 1) return 5;
    if (job == 2) return KEEP | 5;
    if (job == 3) return KEEP | FLIP | 5;
    return STRIP;
}

// finds the first wrong switch from the left, rings it and says what's wrong
static string check() {
    ringed = 0;
    Wires w = readWires(x, instruction);
    int wrong = instruction ^ wanted();  // the ones that don't match
    if (!wrong) return "";

    if (job == 4) {
        for (int bit = 7; bit >= 0; bit--)
            if ((wrong >> bit) & 1) {
                ringed = 1 << bit;
                string name = bit < 4 ? "the switch worth " + to_string(1 << bit) : SWITCH_NAMES[7 - bit];
                return "Not quite. Look at " + name + ": the strip says " + ((STRIP >> bit) & 1 ? "1" : "0") +
                       ", but yours is " + ((instruction >> bit) & 1 ? "1" : "0") + ".";
            }
    }

    string start = "That would make x " + to_string(w.sum) + ". ";
    if (wrong & KEEP) {
        ringed = KEEP;
        return start + (job == 2 ? "KEEP is off, so the old x can't get in. Turn it on."
                                 : "KEEP is off, so there's no old x to take 5 from. Turn it on.");
    }
    if (wrong & FLIP) {
        ringed = FLIP;
        return start + "It's still adding. Turn on FLIP.";
    }
    ringed = wrong & 15;
    if (job > 1) return start + "The number switches say " + to_string(w.number) + ". For 5, turn on 4 and 1.";
    if (w.number == 0) return start + "Turn on the switches worth 4 and 1.";
    return start + "For 5, turn on 4 and 1, and nothing else.";
}

// One box on the board. Rows and columns count from 1:
// columns 1-4 what to do, 5 a gap, 6-9 the number, 10 the number written normally
enum Row { PAPER = 1, HEADS, LABELS, SWITCHES, WIRES, OLD_X, NUMBER, RULE, NEW_X };

static string cell(int row, int column, int width, const string& style, const string& inside, bool shown = true) {
    return "<span class='" + style + (shown ? "" : " unseen") + "' style='grid-area:" + to_string(row) + "/" + to_string(column) +
           "/auto/span " + to_string(width) + "'>" + inside + "</span>";
}

static string drawStrip() {
    string bits = toBits(STRIP, 8), digits;
    for (int i = 0; i < 8; i++)
        digits += string(i == 4 ? "<i></i>" : "") + "<b" + (job == 4 && (ringed >> (7 - i)) & 1 ? " class='ring'" : "") + ">" + bits[i] + "</b>";
    string style = string("strip wide") + (job == 4 && arrived ? " fresh" : "");
    return cell(PAPER, 1, 9, style, digits, job >= 4);
}

// locked, so pressing it only shows a message
static string laterBit(int bit) {
    return "<button type='button' class='bit locked' aria-label='A switch for later' data-do='machine.later' data-n='" + to_string(bit) + "'>0</button>";
}

static string drawSwitches() {
    string html = cell(HEADS, 1, 4, "over", "what to do") + cell(HEADS, 6, 4, "over", "the number");
    string names, switches;
    for (int bit = 7; bit >= 0; bit--) {
        int column = bit > 3 ? 8 - bit : 9 - bit;
        int flag = 1 << bit;
        bool met = bit < 4 || (flag == KEEP && job >= 2) || (flag == FLIP && job >= 3);
        bool isNew = arrived && ((flag == KEEP && job == 2) || (flag == FLIP && job == 3));
        const string& name = SWITCH_NAMES[7 - bit];

        names += cell(LABELS, column, 1, met ? "name" : "name dim", met ? name : "?");
        switches += cell(SWITCHES, column, 1, string("socket") + (ringed & flag ? " ring" : "") + (isNew ? " fresh" : "") + (met ? "" : " dim"),
                         met ? bitButton(instruction & flag, bit < 4 ? "Switch worth " + name : name, "machine.bit", bit) : laterBit(bit));
    }
    return html + names + switches;
}

static string sumRow(int row, const string& name, const string& sign, int number, const string& style = "") {
    string html = cell(row, 1, 3, "sum-name" + (style == " dim" ? style : ""), name) + cell(row, 4, 1, "sign", sign);
    for (int i = 0; i < 4; i++) html += cell(row, 6 + i, 1, "cell" + style, lampIcon((number >> (3 - i)) & 1));
    return html + cell(row, 10, 1, "total" + style, to_string(number));
}

static string drawSum(bool moved) {
    Wires w = readWires(boardX, instruction);
    string html = cell(WIRES, 3, 1, string("tap") + (w.keep ? " on" : ""), "", job >= 2);
    html += cell(WIRES, 4, 1, string("tap long") + (w.flip ? " on" : ""), "", job >= 3);
    // shows the number before it's flipped, or the sum looks wrong
    string oldName = job >= 2 && !w.keep ? "old x<small>KEEP is off</small>" : boardX != x ? "x was" : "old x";
    html += sumRow(OLD_X, oldName, "", w.left,
                   job == 1 ? " dim" : moved ? " rises" : "");  // not used in job 1
    html += sumRow(NUMBER, "number", w.flip ? "-" : "+", w.number);
    html += cell(RULE, 1, 10, "rule", "");
    html += sumRow(NEW_X, "new x", "=", w.sum, moved ? " waits-for-old" : "");
    return html;
}

static void drawBoard(bool moved = false) {
    setHtml("machine-board", drawStrip() + drawSwitches() + drawSum(moved));
    setText("machine-words", describe(instruction));
    arrived = false;
}

static void drawJob() {
    static const string TODO[4] = {"Put 5 into x.", "Now add 5 more.", "Now take 5 away.", "Now copy this strip."};
    static const string MORE[4] = {
        "Turn on the switches that make 5, then press Save to x.",
        "The 5 is still set. KEEP is a new switch that lets the old x into your adder.",
        "The 5 is still set. FLIP is new. It flips the + into a&nbsp;-.",
        "The compiler makes it from <code>x = x + 1</code>. Match it with your switches.",
    };
    bool ready = job <= 4 && instruction == wanted();
    setClass("machine-save", "ready", ready);
    if (job > 4) return setHtml("machine-job", jobBox(5, 4, said + aside, ""));

    // once you've done it, the help line says what changed
    string more = MORE[job - 1];
    if (job == 2 && instruction & KEEP) more = "KEEP is letting the old x into your adder.";
    if (job == 3 && instruction & FLIP) more = "FLIP turned the + into a&nbsp;-.";
    if (job > 1 && ready) more += " Now press Save to x.";
    setHtml("machine-job", jobBox(job, 4, !aside.empty() ? aside : trouble.empty() ? said : trouble, TODO[job - 1], more, aside.empty() && !trouble.empty()));
}

static void drawX() { setHtml("machine-x", "<span class='bump'>" + to_string(x) + "</span>"); }

static void save() {
    if (emscripten_get_now() - savedAt < 500) return;  // ignore double clicks
    aside = "";
    boardX = x;
    if (job <= 4) {
        trouble = check();
        if (!trouble.empty()) return playWrong(), drawBoard(), drawJob();  // a wrong Save never changes x
    }

    int before = x;
    Wires w = readWires(x, instruction);
    x = w.sum;
    savedAt = emscripten_get_now();

    string sum = to_string(w.left) + (w.flip ? " - " : " + ") + to_string(w.number) + " = " + to_string(x) + ". ";
    if (job == 1) said = "Yes! x is 5.";
    if (job == 2) said = "Yes! " + sum + "x is 10.";
    if (job == 3) said = "Yes! " + sum + "x is 5 again.";
    if (job == 4) said = "x went from 5 to 6, like at the start!";
    if (job > 4) {  // free play
        string rolled = rollNote(before, instruction);
        said = !rolled.empty() ? rolled : w.keep ? sum + "x is " + to_string(x) + "." : "x is " + to_string(x) + ".";
    }
    if (job < 4) playRight();
    if (job > 4) playBar(x);
    if (job == 4) goalDone("part-4");
    if (job <= 4) {
        job++;
        arrived = true;
    }

    drawBoard();
    drawX();
    drawJob();
}

void machineStart() {
    drawBoard();
    drawX();
    drawJob();
}

void machineAction(const string& what, int n) {
    if (what == "save") return save();
    if (what == "later") {
        aside = job > 4 ? " You'll find out what the ? switches do in part 5." : "You'll find out what this one does soon.";
        drawJob();
    }
    if (what == "bit") {
        instruction ^= 1 << n;
        trouble = aside = "";
        ringed = 0;
        bool moved = boardX != x && instruction & KEEP;  // the answer moves up into "old x"
        boardX = x;
        drawBoard(moved);
        drawJob();
    }
}
