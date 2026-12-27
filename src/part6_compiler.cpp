// Part 6: the compiler. Letters are numbers, so it never has to read.
//   1. which number means +?
//   2. take it away from every number, only the + leaves 0
//   3. what to write down for a +
//   4. compile 40 lines
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <cstdlib>
#include <emscripten.h>
#include <emscripten/eventloop.h>
#include <cmath>
#include <vector>

using std::string;
using std::to_string;

static const string PLUS_ONE = "x = x + 1";

// if you find this number, write down these switches
struct Rule { int letter; int switches; };
static const std::vector<Rule> RULES = {
    {43, KEEP}, {45, KEEP | FLIP},  // + and - go in the left half
    {49, 1}, {50, 2}, {51, 3}, {52, 4}, {53, 5},  // the digits go in the right half
    {54, 6}, {55, 7}, {56, 8}, {57, 9},
};

// take away the number we're looking for, 0 means it's a match
static int readersCompiler(const string& line) {
    int instruction = 0;
    for (char letter : line)
        for (const Rule& rule : RULES)
            if (letter - rule.letter == 0) instruction |= rule.switches;
    return instruction;
}

static string halfOf(const Rule& rule) { return rule.switches > 15 ? toBits(rule.switches >> 4, 4) : toBits(rule.switches, 4); }

void compilerTyping(const string& text) {
    string html;
    int count = 0;
    for (size_t i = 0; i < text.size() && count < 14;) {
        // é and emoji take two to four bytes, so join them into one number
        unsigned char first = text[i];
        int bytes = first < 0x80 ? 1 : first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
        int number = bytes == 1 ? first : first & (0xFF >> (bytes + 1));
        for (int b = 1; b < bytes && i + b < text.size(); b++) number = number * 64 + (text[i + b] & 63);
        string letter = text.substr(i, bytes);
        i += bytes;

        if (number < 32 || number == 0x200D || number == 0xFE0F) continue;  // invisible ones
        html += "<span class='letter'><b>" + (letter == " " ? "space" : escapeHtml(letter)) + "</b>" + to_string(number) + "</span>";
        count++;
    }
    setHtml("letters-out", html.empty() ? "<span class='empty'>Type something, and its numbers show up here.</span>" : html);
}

static int question = 1;  // 4 = the 40 lines, 5 = finished
static int wrongPick = -1;  // last wrong button, gets a red outline
static bool taking = false;  // question 2: the row is filling in
static double changedAt = 0; // when the question last changed

static void drawJob() {
    string html;
    if (question == 1) {
        string said = wrongPick < 0 ? ""
            : "Not quite. " + string(wrongPick == '=' ? "61 is the number for =." : "49 is the number for the digit 1.") + " Look right under the +.";
        html = jobBox(1, 4, said, "Which number means +?", "", wrongPick >= 0);
    } else if (question == 2) {
        html = jobBox(2, 4, "Yes, 43. But the machine can't see a +. It can only do math.", "Take 43 away from every number.");
    } else if (question == 3) {
        string said = wrongPick < 0 ? "Only the + left 0. That's how the machine finds it."
                                    : "Not quite. That one has FLIP on, so it takes away. Pick the one that adds.";
        html = jobBox(3, 4, said, "What should it write down for a +?", "", wrongPick >= 0);
    } else if (question == 4) {
        html = jobBox(4, 4, "Yes, KEEP adds. That's one rule. Here are the rest.", "Now give your compiler 40 lines of code.",
                      "They're all like <code>x = x + 1</code>, with other numbers.");
    } else {
        html = jobBox(5, 4, "40 lines done. And it never knew what a plus sign was.", "");
    }
    setHtml("build-job", html);
}

static string pickButton(const string& text, int n) {
    return "<button type='button' class='choice code" + string(n == wrongPick ? " wrong" : "") + "' data-do='compiler.pick' data-n='" + to_string(n) + "'>" + text + "</button>";
}

// questions 1 to 3: the line, its numbers, and a rule with two blanks
static string drawQuestion() {
    string line, numbers, left;
    int column = 0;
    for (char letter : PLUS_ONE) {
        if (letter == ' ') continue;  // the name box above already covers spaces
        bool plus = letter == '+';
        string shade = plus && (wrongPick >= 0 || question == 3) ? " class='hl'" : "";
        line += "<td" + shade + ">" + letter + "</td>";
        numbers += "<td" + shade + ">" + to_string((int)letter) + "</td>";
        string style = taking ? " class='fades' style='--i:" + to_string(3 * column++) + "'" : plus ? " class='hl found'" : "";  // one at a time, then ring the 0
        left += "<td" + style + "><b>" + to_string(letter - 43) + "</b></td>";
    }
    string blank = "<span class='blank' role='img' aria-label='blank'>?</span>";
    string html = "<img src='art/compiler.png' alt='The compiler from the start' width='160' height='160'><table class='line-numbers'><tr class='letters-row'><th scope='row'>The line</th>" + line + "</tr>"
                  "<tr><th scope='row'>As numbers</th>" + numbers + "</tr>"
                  "<tr class='" + (question == 3 || taking ? "" : "unseen") + "'><th scope='row'>Take away 43</th>" + left + "</tr></table>"
                  "<p class='your-rule'>Your rule: if it finds " + (question == 1 ? blank : "<b class='filled'>43</b>") + " write " + blank + "</p>";

    // the right answer is never the first button
    if (question == 1)  // same order as the line
        return html + "<div class='choices' role='group' aria-label='The number for +'>" + pickButton("61", '=') + pickButton("43", '+') + pickButton("49", '1') + "</div>";
    if (question == 2)
        return html + "<div class='choices" + (taking ? " unseen" : "") + "'><button type='button' class='action' data-do='compiler.take'>Take away 43</button></div>";
    return html + "<div class='choices from-4' role='group' aria-label='What to write down for a +'><span class='label'>From part 4:</span>"
                  "<span>" + pickButton("0011", KEEP | FLIP) + " KEEP, FLIP: takes away</span><span>" + pickButton("0010", KEEP) + " KEEP: adds</span></div>";
}

static bool uses(const string& line, const Rule& rule) { return line.find((char)rule.letter) != string::npos; }

// headings for the chart, the digits get three columns (two on a phone)
static string chartHeads(const string& first, int times) {
    string html = "<div class='heads" + string(times > 1 ? " digits" : "") + "' aria-hidden='true'>";
    for (int i = 0; i < times; i++) html += "<p><span>" + first + "</span><span>its number</span><i></i><span>switches</span></p>";
    return html + "</div>";
}

// question 4: every rule, in the half it fills
static string drawChart() {
    string halves[2];
    for (int i = 0; i < (int)RULES.size(); i++) {
        const Rule& rule = RULES[i];
        halves[rule.switches > 15 ? 0 : 1] += "<li id='rule-" + to_string(i) + "' class='fades" + (uses(PLUS_ONE, rule) ? " used" : "") + "' style='--i:" + to_string(i) + "'><b>" + (char)rule.letter +
                                              "</b> <span>" + to_string(rule.letter) + "</span> <i aria-label='becomes'>→</i> <code>" + halfOf(rule) + "</code></li>";
    }
    return "<div class='rules'><div><p class='over'>what to do</p>" + chartHeads("sign", 1) + "<ul>" + halves[0] + "</ul></div>"
           "<div><p class='over'>the number</p>" + chartHeads("digit", 3) + "<ul class='digits'>" + halves[1] + "</ul></div></div>"
           "<div class='sample'><code id='build-line'></code> <span id='build-machine' class='idle'>" + loop("compiler", 4, 80, "goes into the compiler, and out comes", "0.6s", 8) + "</span> <span id='build-strip'></span>"
           "<output id='build-count' class='unseen' aria-live='off'></output>"
           "<button type='button' class='action' data-do='compiler.many'>Translate 40 lines</button></div>";
}

// one line going through the compiler, and the two rules it used
static void drawSample(const string& line) {
    setHtml("build-line", "x = x <u>" + line.substr(6, 1) + "</u> <u>" + line.substr(8) + "</u>");
    setHtml("build-strip", strip(readersCompiler(line)));
    for (int i = 0; i < (int)RULES.size(); i++) setClass("rule-" + to_string(i), "used", uses(line, RULES[i]));
}

static void drawBuild() {
    drawJob();
    setHtml("build-view", question <= 3 ? drawQuestion() : drawChart());
    if (question > 3) drawSample(PLUS_ONE);
}

static void nextQuestion() {
    question++;
    wrongPick = -1;
    changedAt = emscripten_get_now();
    drawBuild();
}

// ignore the second half of a double click
static bool tooSoon() { return emscripten_get_now() - changedAt < 400; }

static void pick(int n) {
    if (tooSoon()) return;
    if ((question == 1 && n == 43) || (question == 3 && n == KEEP)) {
        playRight();
        nextQuestion();
        return catchFocus("build-view");  // next button to press
    }
    playWrong();
    wrongPick = n;
    drawBuild();
}

// the next question waits until the row has filled in
static void takeAway() {
    if (question != 2 || taking || tooSoon()) return;
    auto done = [](void*) {
        taking = false;
        playRight();
        nextQuestion();
        catchFocus("build-view");
    };
    if (lessMotion()) return done(nullptr);
    taking = true;
    setHtml("build-view", drawQuestion());
    emscripten_set_timeout(done, 1700, nullptr);
}

// the 40 lines
static const int LINES = 40;
static std::vector<string> lines;
static int translated = LINES;  // how many are done, fewer than LINES means it's busy

static void finishMany() {
    setClass("build-machine", "idle", true);
    string hex;
    for (const string& line : lines) hex += toHex(readersCompiler(line)) + " ";
    setText("build-hex", hex);
    setHidden("build-hex-extra", false);
    setHidden("build-real", false);
    question = 5;
    drawJob();
    goalDone("part-6");
}

static void translateOne() {
    drawSample(lines[translated]);
    setClass("many-" + to_string(translated), "unseen", false);
    setClass("many-" + to_string(translated), "fades", true);
    translated++;
    setText("build-count", to_string(translated) + " of " + to_string(LINES));
}

// each line waits a bit less than the last one, about 4 seconds in total
static void translateNext(void*) {
    translateOne();
    playCompiler(1);
    if (translated == LINES) return finishMany();
    double wait = 390 * std::pow(0.9, translated - 1);
    emscripten_set_timeout(translateNext, wait, nullptr);
}

static void translateMany() {
    if (question < 4 || translated < LINES || tooSoon()) return;
    lines.clear();
    string html;
    while ((int)lines.size() < LINES) {
        string line = string("x = x ") + (std::rand() % 2 ? '+' : '-') + " " + to_string(1 + std::rand() % 9);
        if (!lines.empty() && line == lines.back()) continue;  // two the same in a row looks like a mistake
        html += "<li class='unseen' id='many-" + to_string(lines.size()) + "'><code>" + line + "</code>" + strip(readersCompiler(line), true) + "</li>";
        lines.push_back(line);
    }
    setHtml("build-many", html);
    setClass("build-count", "unseen", false);
    translated = 0;
    if (lessMotion()) {  // all at once
        while (translated < LINES) translateOne();
        return finishMany();
    }
    setClass("build-machine", "idle", false);
    translateNext(nullptr);
}

// translating by hand
static const std::vector<string> BY_HAND = {"x = x + 1", "x = x - 3", "x = x + 6"};
static int handLine = 0;  // which line you're on
static int handBits = 0;  // switches set so far
static bool handDone = false;

static string handHalf(const string& title, const string& codes, int from) {
    string html = "<div><p class='over'>" + title + "</p><div class='four'>";
    for (int bit = from; bit > from - 4; bit--)
        html += bitButton((handBits >> bit) & 1, SWITCH_NAMES[7 - bit], "compiler.bit", bit);
    return html + "</div><ul class='codes'>" + codes + "</ul></div>";
}

static void drawByHand() {
    string signs, digits;
    for (const Rule& rule : RULES)
        (rule.switches > 15 ? signs : digits) += string("<li><b>") + (char)rule.letter + "</b> <code>" + halfOf(rule) + "</code></li>";
    setText("byhand-line", BY_HAND[handLine]);
    setHtml("byhand-bits", handHalf("from the + or -", signs, 7) + handHalf("from the digit", digits, 3));
}

static void sayByHand(const string& text, bool bad) {
    setHtml("byhand-note", text);
    setClass("byhand-note", "bad", bad);
}

static void checkByHand() {
    if (handDone) return;
    const string& line = BY_HAND[handLine];
    int want = readersCompiler(line);
    int left = handBits >> 4, right = handBits & 15;
    string sign(1, line[6]), digit(1, line[8]);

    if (left == (want & 15) && right == want >> 4 && handBits != want)
        return sayByHand("You've got both halves, but they're swapped. The + or - goes on the left.", true);
    if (left != want >> 4)
        return sayByHand("The left half is wrong. This line has a " + sign + ", so it needs " + toBits(want >> 4, 4) + ". Yours says " + toBits(left, 4) + ".", true);
    if (right != (want & 15))
        return sayByHand("The right half is wrong. A " + digit + " is " + toBits(want & 15, 4) + ". Yours says " + toBits(right, 4) + ".", true);

    if (handLine + 1 == (int)BY_HAND.size()) {
        handDone = true;
        setDisabled("byhand-check", true);
        sayByHand("That's three. A small app has thousands of lines.", false);
        catchFocus("byhand-note");
        goalDone("goal-byhand");
        return;
    }
    handLine++;
    handBits = 0;
    sayByHand("Yes! Next: <code>" + BY_HAND[handLine] + "</code>", false);
    drawByHand();
}

void compilerStart() {
    compilerTyping("hi");
    drawBuild();
    drawByHand();
}

void compilerAction(const string& what, int n) {
    if (what == "pick" && (question == 1 || question == 3)) pick(n);
    if (what == "take") takeAway();
    if (what == "many") translateMany();
    if (what == "check") {
        checkByHand();
        showAll("byhand-note");  // the answer can be off the bottom of the screen
    }
    if (what == "bit" && !handDone) {
        handBits ^= 1 << n;
        sayByHand("", false);
        drawByHand();
    }
}
