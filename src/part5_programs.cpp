// Part 5: programs
//   1. run three rows, get one bar
//   2. add a JUMP row, get a staircase
//   3. change any switch, get a new picture
#include "draw.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include "runner.h"

using std::string;
using std::to_string;

static const std::vector<int> STAIRS = {
    9,                // x = 9
    SHOW | KEEP,      // draw x
    KEEP | FLIP | 1,  // x = x - 1
    JUMP | 1,         // if x isn't 0, go to row 1
};
static const Outcome FIRST_PICTURE = runAll(STAIRS);

static Runner runner("programs", false);
static int stepNow = 1;  // 4 = finished, free play
static string said;
static string todo = "Now click any switch in the list, and run it again.";
static string more = "Not sure? Try the switch under 4 in row 0.";
static bool edited = false;  // changed since the last run
static bool early = false;  // clicked a switch before it's unlocked

static std::vector<int> lastProgram = STAIRS;  // last one that ran, and what it drew
static Outcome lastPicture = FIRST_PICTURE;

static void drawJob() {
    bool added = runner.program.size() == STAIRS.size();
    string html, soon = early ? "You can change these soon. First:" : "";
    if (stepNow == 1) html = jobBox(1, 3, soon, "Press Run.", "SHOW is a new switch. It draws x on the screen. KEEP is on with it, so x isn't lost.");
    else if (stepNow == 2 && !added) html = jobBox(2, 3, early ? soon : said, "Add a JUMP row, then run it again.", "JUMP sends the machine back to an earlier row.");
    else if (stepNow == 2) html = jobBox(2, 3, early ? soon : "Row 3 is in.", "Now press Run.", "If x isn't 0 yet, row 3 sends the machine back to row 1.");
    else if (stepNow == 3 && edited) html = jobBox(3, 3, said, "Now press Run to see what it does.");
    else if (stepNow == 3) html = jobBox(3, 3, said, todo, more);
    else html = jobBox(4, 3, said, "");
    setHtml("programs-job", html);
}

// the two challenges
static void checkGoals() {
    Outcome result = runAll(runner.program);

    if (climbs(result.output)) goalDone("goal-climb");
    if (result.forever) goalDone("goal-forever");
}

// what did their program do?
static void judge() {
    Outcome now = runAll(runner.program);
    bool sameProgram = runner.program == lastProgram;
    bool samePicture = now.output == lastPicture.output && now.forever == lastPicture.forever;
    lastProgram = runner.program;
    edited = false;

    if (now.output.empty()) {
        said = now.forever ? "It's going round and round, but no row it reaches has SHOW on, so it never draws."
                           : "It stopped without drawing anything, because no row it reached has SHOW on.";
        todo = "Turn on SHOW in any row, and run it again.";
        more = "";
        return drawJob();
    }
    todo = "Click another switch, and run it again.";
    more = "Not sure? Try the switch under 4 in row 0.";
    lastPicture = now;

    if (now.output == FIRST_PICTURE.output && (stepNow == 3 || !samePicture)) {
        said = runner.program == STAIRS ? "That's the first picture. Change a switch to get a new one."
                                        : "Same picture as before. That didn't change anything you can see.";
    } else if (samePicture) {
        if (sameProgram && now.forever) return drawJob();  // already said it
        said = sameProgram ? "Same switches, so it's the same picture." : "Same picture. That didn't change anything you can see.";
    } else {
        string coding = stepNow == 3 ? " You just changed a program. That's coding." : "";
        size_t bars = now.output.size();
        if (now.forever) said = "This one never stops! x is never 0 when it gets to JUMP, so it keeps going back." + coding;
        else if (stepNow == 3) said = "New picture!" + coding;
        else said = "New picture! " + to_string(bars) + (bars == 1 ? " bar" : " bars") + " this time.";
        stepNow = 4;
        goalDone("part-5");
    }
    drawJob();
}

static void whenItStops() {
    early = false;
    if (stepNow == 1) {
        stepNow = 2;
        runner.firstWait = 450;
        playRight();
        said = "One bar. Then it ran out of rows.";
        runner.lastLine = "<div class='line add'><button type='button' data-do='programs.addrow'>+ Add a JUMP row</button></div>";
        runner.draw();
    } else if (stepNow == 2 && runner.program.size() == STAIRS.size()) {
        stepNow = 3;
        playRight();
        said = "Nine bars from four rows! It kept going back until x was 0.";
        runner.setEditable(true);
        setClass("programs-rows", "fresh", true);
        setClass("programs-more", "unseen", false);
    } else if (stepNow >= 3) {
        return judge();
    }
    drawJob();
}

static void addRow() {
    early = false;
    runner.jumpKnown = true;
    runner.lastLine = "";
    runner.load(STAIRS);
    runner.askToRun(true);
    drawJob();
    catchFocus("programs-run");
}

// hex
static int hexSwitches = KEEP | 1;

static void drawHex() {
    string html, digits = toHex(hexSwitches);
    for (int group = 0; group < 2; group++) {
        int shift = group == 0 ? 4 : 0;
        int value = (hexSwitches >> shift) & 15;
        html += "<div class='hex-group'>";
        for (int place : {8, 4, 2, 1}) html += "<span class='place'>" + to_string(place) + "</span>";
        for (int bit = 3; bit >= 0; bit--)
            html += bitButton((value >> bit) & 1, string(group ? "Right" : "Left") + " group, switch worth " + to_string(1 << bit), "programs.hexbit", shift + bit);
        html += string("<output aria-live='off'>") + digits[group] + "</output><small>" + (value > 9 ? to_string(value) + " is " + digits[group] : "") + "</small></div>";
    }
    setHtml("hex-toy", html);
    setText("hex-show", runner.showHex ? "Hide hex" : "Show hex in the program above");
}

void programsStart() {
    runner.jumpKnown = false;
    runner.pointAtDone = true;
    runner.firstWait = 800;  // slow the first time, so you can watch it go down the rows
    runner.lastLine = "<div class='line add'></div>";  // leaves space for row 3
    runner.onRun = checkGoals;
    runner.onEarly = [] { early = true; drawJob(); };
    runner.onStop = whenItStops;
    runner.onForever = [] { if (stepNow >= 3) judge(); };
    runner.onEdit = [](int row) {
        edited = true;
        if (stepNow == 3) said = "Row " + to_string(row) + " now says: " + describe(runner.program[row]) + ".";
        if (stepNow == 4) said = "You changed a program. That's coding. Press Run to see what this one does.";
        drawJob();
    };
    runner.load({STAIRS.begin(), STAIRS.begin() + 3});
    drawJob();
    drawHex();
}

void programsAction(const string& what, int n) {
    if (what == "addrow") {
        if (stepNow == 2) addRow();
    } else if (what == "hexbit") {
        hexSwitches ^= 1 << n;
        drawHex();
    } else if (what == "hexshow") {
        runner.showHex = !runner.showHex;
        setClass("programs-rows", "with-hex", runner.showHex);
        runner.draw();
        drawHex();
    } else if (what == "restore") {
        if (stepNow < 3) return;
        runner.load(STAIRS);
        runner.setStatus("The first program is back.");
        runner.askToRun(true);
        edited = false;
        lastProgram = STAIRS;
        lastPicture = FIRST_PICTURE;
        said = string("The first program is back.") + (stepNow == 4 ? " Press Run, or change a switch." : "");
        drawJob();
    } else {
        runner.action(what, n);
    }
}
