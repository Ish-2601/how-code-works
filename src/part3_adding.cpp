// Part 3: adding
//   1. count with only 0 and 1
//   2. find the gates that give 0 + 1 and 1 + 1
//   3. line up four columns to add bigger numbers
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <emscripten.h>

using std::string;
using std::to_string;

static const Gate GATES[3] = {Gate::AND, Gate::OR, Gate::XOR};
static const string NAMES[3] = {"AND", "OR", "XOR"};

// step 1
static int count = 0;
static bool madeFive = false;

static void drawCount(bool rolledOver = false) {
    string places, bits, sum;
    for (int i = 3; i >= 0; i--) {  // biggest on the left
        int place = 1 << i;
        bool on = count & place;
        places += "<span class='place'>" + to_string(place) + "</span>";
        bits += bitButton(on, "Lamp worth " + to_string(place), "adding.count", place);
        if (on) sum += (sum.empty() ? "" : " + ") + to_string(place);
    }
    setHtml("count-bits", "<div class='sum-row'><span class='sum-name'>worth</span>" + places + "<span></span></div>" +
                          "<div class='sum-row'><span></span>" + bits + "<output aria-live='off'><span class='bump'>" + to_string(count) + "</span></output></div>");

    string note;
    if (rolledOver) note = rollNote(15, 1, "four lamps");
    else if (count == 0) note = "All off means 0.";
    else if (sum.find('+') == string::npos) note = "Only the " + sum + " is on, so that's " + sum + ".";
    else note = sum + " = " + to_string(count) + ".";
    setText("count-note", note);

    if (count == 5 && !madeFive) {
        madeFive = true;
        playRight();
    }
    setHtml("count-job", madeFive ? jobBox(1, 3, count == 5 ? "That's 5! Step 2 is next." : "You made 5. Step 2 is next.", "")
                                  : jobBox(1, 3, "", "Click the lamps to make 5."));
}

// step 2
// Adding two lamps gives 0, 1 or 2, so the answer needs two lamps (worth 2 and 1).
// You light the answers first, then find the gate that works each lamp.
static int twos(int a, int b) { return (a + b) >> 1; }
static int ones(int a, int b) { return (a + b) & 1; }

enum Stage { ZERO_ONE, ONE_ONE, FIND_TWOS, FIND_ONES, MATCHED };
static int stage = ZERO_ONE;
static int wrongLamp = 0;  // the wrong lamp they just clicked (2 or 1), 0 = none
static int wrongGate = -1;  // the wrong gate they just picked, -1 = none
static double stageAt = 0;        // when the question last changed
static bool adderOpen = false;  // opens after step 2

static bool matches(int pick, int (*want)(int, int)) {
    for (int i = 0; i < 4; i++)
        if (runGate(GATES[pick], i >> 1, i & 1) != want(i >> 1, i & 1)) return false;
    return true;
}

// first row where the gate and the lamp don't agree
static string whyNot(int pick, int (*want)(int, int), const string& lamp) {
    for (int i = 0; i < 4; i++) {
        int a = i >> 1, b = i & 1;
        bool got = runGate(GATES[pick], a, b), should = want(a, b);
        if (got != should)
            return "Not quite. Look at the " + to_string(a) + " + " + to_string(b) + " row: " + NAMES[pick] + " is " +
                   (got ? "on" : "off") + ", but the lamp worth " + lamp + " is " + (should ? "on" : "off") + ".";
    }
    return "";
}

static void drawMatchJob() {
    string said, job;
    if (stage == ZERO_ONE) {
        said = "0 + 0 is done for you. Both lamps stay off.";
        job = "0 + 1 is 1. Click the lamp that makes 1.";
    } else if (stage == ONE_ONE) {
        said = "Yes! 1 + 0 is 1 too, so that row is done.";
        job = "1 + 1 is 2. Click the lamp that makes 2.";
    } else if (stage == FIND_TWOS) {
        said = "You did the adding. Now find gates that can do it for you.";
        job = "The lamp worth 2 is on only when A and B are both on. Which gate does that?";
    } else if (stage == FIND_ONES) {
        said = "Yes, AND! Now the other lamp.";
        job = "The lamp worth 1 is on when exactly one of A and B is on. Which gate does that?";
    } else {
        said = "Yes! AND lights the 2, and XOR lights the 1. Side by side, they can add. Step 3 is next.";
    }
    if (wrongLamp) said = "That lamp is worth " + to_string(wrongLamp) + ". You need " + to_string(3 - wrongLamp) + ".";
    if (wrongGate >= 0) said = stage == FIND_TWOS ? whyNot(wrongGate, twos, "2") : whyNot(wrongGate, ones, "1");
    setHtml("match-job", jobBox(2, 3, said, job, "", wrongLamp || wrongGate >= 0));
}

static void drawMatch() {
    // the current row, and the finished ones
    int now = stage == ZERO_ONE ? 1 : stage == ONE_ONE ? 3 : -1;
    int finished = stage == ZERO_ONE ? 1 : stage == ONE_ONE ? 3 : 4;
    int column = stage == FIND_TWOS ? 0 : stage == FIND_ONES ? 1 : -1;  // which lamp needs a gate now

    string rows;
    for (int i = 0; i < 4; i++) {
        int a = i >> 1, b = i & 1;
        int answer[2] = {twos(a, b), ones(a, b)};
        rows += string("<tr") + (i == now ? " class='now'" : "") + "><td>" + to_string(a) + " + " + to_string(b) + "</td><td class='total'>" + to_string(a + b) + "</td>";
        for (int c = 0; c < 2; c++) {
            int worth = 2 - c;
            string lamp = i == now ? bitButton(false, "Lamp worth " + to_string(worth), "adding.light", worth)
                        : i < finished ? lampIcon(answer[c]) : "<i class='lamp later' role='img' aria-label='not yet'></i>";
            string cls = c == column ? "hl" : i == now && worth == wrongLamp ? "off" : "";
            rows += "<td class='" + cls + "'>" + lamp + "</td>";
        }
        rows += "<td class='gap'></td>";
        if (stage < FIND_TWOS && i == 0) rows += "<td class='soon' colspan='3' rowspan='5'>Next, you'll find gates that can do this for you.</td>";
        for (int g = 0; g < 3 && stage >= FIND_TWOS; g++) {
            bool lit = runGate(GATES[g], a, b);
            string cls = g != wrongGate ? "" : lit == (bool)answer[column] ? "hl" : "hl off";
            rows += "<td class='gate " + cls + "'>" + lampIcon(lit) + "</td>";
        }
        rows += "</tr>";
    }
    // the last row says which gate works each lamp
    auto found = [](bool yes, const string& gate) { return yes ? "<b class='chip'>" + gate + "</b>" : string("?"); };
    rows += "<tr class='gate found-row'><td colspan='2'>gate</td><td>" + found(stage > FIND_TWOS, "AND") + "</td><td>" + found(stage > FIND_ONES, "XOR") + "</td><td class='gap'></td>" + (stage < FIND_TWOS ? "" : "<td colspan='3'></td>") + "</tr>";
    setHtml("match-table", rows);
    setClass("match-whole", "answers-first", stage < FIND_TWOS);  // hides the gates but keeps their space

    string choices;
    if (column >= 0)
        for (int g = 0; g < 3; g++)
            choices += "<button type='button' class='choice" + string(g == wrongGate ? " wrong" : "") + "' data-do='adding.gate' data-n='" + to_string(g) + "'>" + NAMES[g] + "</button>";
    setHtml("gate-choices", choices);

    drawMatchJob();
    if (stage == MATCHED) adderOpen = true;
    setHidden("adder-step", !adderOpen);
    setHidden("adder-locked", adderOpen);
}

static void nextStage() {
    stage++;
    wrongLamp = 0;
    wrongGate = -1;
    stageAt = emscripten_get_now();
    playRight();
    drawMatch();
    catchFocus(stage == ONE_ONE ? "match-table" : stage == MATCHED ? "match-job" : "gate-choices");
}

// new buttons land where the old ones were, so ignore the second half of a double click
static bool tooSoon() { return emscripten_get_now() - stageAt < 400; }

static void lightLamp(int worth) {
    if (stage > ONE_ONE || tooSoon()) return;
    if (worth == (stage == ZERO_ONE ? 1 : 2)) return nextStage();
    wrongLamp = worth;
    playWrong();
    drawMatch();
}

static void pickGate(int gate) {
    if ((stage != FIND_TWOS && stage != FIND_ONES) || tooSoon()) return;
    if (matches(gate, stage == FIND_TWOS ? twos : ones)) return nextStage();
    wrongGate = gate;
    playWrong();
    drawMatch();
}

// step 3
static int top = 5, bottom = 0;  // one click away from a carry
static int carriesShown = 0;  // so only new carries slide in
static bool carriedOnce = false;  // done 5 + 1

static string sumRow(const string& name, const string& cells, const string& value) {
    return "<div class='sum-row'><span class='sum-name" + string(name.size() == 1 ? " op" : "") + "'>" + name + "</span>" + cells + "<output aria-live='off'>" + value + "</output></div>";
}

// Says why the first column carried. Nothing carries into it, so it's always 1 + 1.
static string whyCarry(const Sum& sum) {
    for (int i = 0; i < 3; i++)
        if (sum.columns[i].carryOut)
            return "1 + 1 in the " + (i ? "column worth " + to_string(1 << i) : string("last column")) +
                   " is too big for one lamp, so it sent a 1 to the next column.";
    return "";
}

static void drawAdderJob(const Sum& sum) {
    string question = to_string(top) + " + " + to_string(bottom);
    string rolled = rollNote(top, bottom, "four lamps");
    string said, job;

    if (top == 5 && bottom == 1) {
        carriedOnce = true;
        said = whyCarry(sum) + " That's a <strong>carry</strong>, like on paper.";
        goalDone("part-3");
    } else if (carriedOnce) {  // free play
        if (!rolled.empty()) said = rolled;
        else if ((top == 6 && bottom == 7) || (top == 7 && bottom == 6)) {
            said = "13! The column worth 4 was 1 + 1 and a carried 1. That's 3, so it kept a 1 and sent a 1.";
            goalDone("goal-sum");
        } else {
            string why = whyCarry(sum);
            said = question + " = " + to_string(sum.total) + ". " + (why.empty() ? "Nothing to carry this time." : why);
        }
    } else if (top == 5) {
        said = !rolled.empty() ? rolled : bottom ? "That's " + question + "." : "This says 5 + 0. Nothing to carry yet.";
        job = "Now make the bottom number 1.";
    } else {
        job = "Make the top number 5 again.";
        said = !rolled.empty() ? rolled : "That's " + question + ". For 5, turn on the lamps worth 4 and 1.";
    }
    setHtml("adder-job", jobBox(3, 3, said, job));
}

static void drawAdder() {
    if (!adderOpen) return;
    Sum sum = add4(top, bottom);  // uses the XOR and AND they found

    string places, carries, topBits, bottomBits, gates, answer;
    int carriesNow = 0;
    for (int i = 3; i >= 0; i--) {
        int place = 1 << i;
        const Column& c = sum.columns[i];
        places += "<span class='place'>" + to_string(place) + "</span>";
        if (c.carryIn) carriesNow |= place;
        carries += !c.carryIn ? "<i></i>" : carriesShown & place ? "<i class='carry on'>1</i>" : "<i class='carry on slides'>1</i>";
        topBits += bitButton(c.a, "Top number, lamp worth " + to_string(place), "adding.top", place);
        bottomBits += bitButton(c.b, "Bottom number, lamp worth " + to_string(place), "adding.bottom", place);
        gates += "<span class='two-gates'><b class='chip'>AND</b><b class='chip'>XOR</b></span>";
        answer += lampIcon(c.digit);
    }
    carriesShown = carriesNow;

    setHtml("adding-adder", sumRow("worth", places, "") +
                            "<div class='sum-row carries'><span class='sum-name" + (carriesNow ? "" : " unseen") + "'>carried</span>" + carries + "</div>" +
                            sumRow("", topBits, to_string(top)) + sumRow("+", bottomBits, to_string(bottom)) +
                            sumRow("gates", gates, "") + "<div class='sum-rule'></div>" + "<div class='answer-row'>" + sumRow("=", answer, to_string(sum.total)) + "</div>");
    drawAdderJob(sum);
}

void addingStart() {
    drawCount();
    drawMatch();
    drawAdder();
}

void addingAction(const string& what, int n) {
    if (what == "count") {
        count ^= n;
        return drawCount();
    }
    if (what == "plus") {
        count = (count + 1) & 15;
        return drawCount(count == 0);
    }
    if (what == "light") lightLamp(n);
    if (what == "gate") pickGate(n);
    if (what == "top") top ^= n;
    if (what == "bottom") bottom ^= n;
    drawAdder();
}
