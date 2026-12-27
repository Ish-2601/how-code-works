// Part 0: compile a line, then run it
#include "compiler.h"
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <emscripten/eventloop.h>

using std::string;
using std::to_string;

static string line = "x = x + 1";
static int x = 5;
static int instruction = -1;  // -1 = not compiled yet

static const int WORK_MS = 900;  // same as --time on #intro-machine in index.html
static int workTimer = 0;  // 0 = not compiling

static void drawJob(int step, const string& said, const string& job, const string& more = "", bool wrong = false) {
    setHtml("intro-job", jobBox(step, 2, said, job, more, wrong));
}

static void forgetInstruction() {
    instruction = -1;
    setHtml("intro-bits", "<span class='blank'>nothing yet</span>");
    setDisabled("intro-run", true);
}

static void stopWorking() {
    if (workTimer) emscripten_clear_timeout(workTimer);
    workTimer = 0;
    setClass("intro-machine", "idle", true);
}

void introStart() {
    setValue("intro-line", line);
    forgetInstruction();
    setText("intro-x", to_string(x));
    drawJob(1, "", "Press Compile it.");
}

void introTyping(const string& text) {
    line = text;
    stopWorking();
    forgetInstruction();
    drawJob(1, "You changed the line, so it needs compiling again.", "Press Compile it.");
}

// message after running a line
static string whatHappened(int before) {
    Wires w = readWires(before, instruction);
    if (w.show) return "x is still " + to_string(x) + ". show(x) draws on a screen, and you haven't built one yet.";
    if (w.keep) {
        string rolled = rollNote(before, w.flip ? -w.number : w.number, "x");
        if (!rolled.empty()) return rolled;
    }
    if (x == before) return "x is " + to_string(x) + ". It was " + to_string(x) + " already.";
    return "x went from " + to_string(before) + " to " + to_string(x) + ". Those eight 1s and 0s did that.";
}

static void showCompiled() {
    stopWorking();
    Compiled result = compile(line);
    if (result.errorLine) {
        playWrong();
        drawJob(1, "The compiler says: " + escapeHtml(result.error), "Change the line and try again.",
                "<code>x = x + 1</code> works.", true);
        goalDone("goal-typo");
        return;
    }
    instruction = result.rows[0].instruction;
    setHtml("intro-bits", "<span class='slides' style='--from:-2.5rem'>" + strip(instruction) + "</span>");
    setDisabled("intro-run", false);
    playRight();
    drawJob(2, "1s and 0s! But x is still " + to_string(x) + ". The compiler only translates.", "Now run it.");
}

void introAction(const string& what, int) {
    if (what == "compile") {
        if (workTimer) return;  // already compiling
        forgetInstruction();
        if (lessMotion()) return showCompiled();
        setClass("intro-machine", "idle", false);
        playCompiler(WORK_MS / 80);
        workTimer = emscripten_set_timeout([](void*) { showCompiled(); }, WORK_MS, nullptr);
    }

    if (what == "run" && instruction >= 0) {
        int before = x;
        x = tick({x, 0}, {instruction}).next.x;
        setHtml("intro-x", "<span class='bump'>" + to_string(x) + "</span>");
        drawJob(3, whatHappened(before), "");
        if (!goalDone("part-0")) playBar(x);  // the light has its own sound
        showAbove("intro-job");  // on phones the bar can cover it
    }
}
