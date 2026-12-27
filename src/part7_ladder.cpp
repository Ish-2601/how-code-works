// Part 7: who compiled the compiler?
// Then the ending, where the first line runs again and goes through every layer.
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <emscripten/eventloop.h>
#include <vector>

using std::string;
using std::to_string;

// newest first
struct Rung { string when, name, story, question, picture; };
static const std::vector<Rung> RUNGS = {
    {"Today", "This page", "Its moving parts are code, written in C++. A compiler called Clang turned them into 1s and 0s.", "Who compiled Clang?",
     "<img src='art/icon.png' alt='' width='96' height='96'>"},
    {"1950s", "The first compilers", "An older compiler. Go back far enough and you reach the first ones. Grace Hopper and others built those with simpler tools.", "What simpler tools?",
     "<img src='art/compiler.png' alt='' width='80' height='80'>"},
    {"1949", "Letters for numbers", "David Wheeler's program let people type A for add. He wrote it in 1s and 0s.", "What did people do before that?",
     "<span class='key' aria-hidden='true'>A</span>"},
    {"1948", "Switches", "In Manchester, England, people put in every 1 and 0 by hand. Just like you did.", "",
     loop("hand", 2, 96, "A hand flipping a switch", "1.8s", 3)},
};
static int answered = 1;  // how many answers are showing

static void drawLadder() {
    for (int i = 0; i < (int)RUNGS.size(); i++) {
        const Rung& rung = RUNGS[i];
        string html = "<span class='empty' aria-hidden='true'>?</span>";
        if (i < answered) {
            html = "<div class='fades'><span class='when'>" + rung.when + "</span><h3>" + rung.name + "</h3><p>" + rung.story + "</p></div>";
            html += "<div class='rung-picture'>" + rung.picture + "</div>";
        } else if (i == answered) {
            html = "<button type='button' class='action' data-do='ladder.ask'>" + RUNGS[i - 1].question + "</button>";
        }
        setHtml("rung-" + to_string(i), html);
        setClass("rung-" + to_string(i), "open", i < answered);
    }
    bool all = answered == (int)RUNGS.size();
    setClass("ladder-rungs", "built", all);  // light up from the bottom
    setClass("ladder-answer", "unseen", !all);
}

// the ending
// Power goes down the left wire through every layer, then back up the right one,
// and x changes. The timing is in style.css, --i is the layer.
static const int OLD_X = 5;
static const int FIRST_LINE = KEEP | 1;  // x = x + 1
static const int POWER_TIME = 5500;  // ms until x changes, same as --all in style.css
static const int LAYERS = 8;
static int finaleTimer = 0;

static string layer(int i, int part, const string& name, const string& picture, const string& why = "") {
    static const char* PAGES[] = {"", "planet", "switches", "adding", "machine", "programs", "compiler"};
    string html = "<li style='--i:" + to_string(i) + "'>";
    if (part) html += "<a class='node' href='#" + string(PAGES[part]) + "' title='Part " + to_string(part) + "' aria-label='Go to part " + to_string(part) + "'>" + to_string(part) + "</a>";
    return html + "<div class='layer'><span class='who'>" + name + "</span><span class='what'>" + picture + "</span><span class='why'>" + why + "</span></div></li>";
}

static void drawFinale() {
    Wires w = readWires(OLD_X, FIRST_LINE);
    Column last = add4(w.left, w.right).columns[0];  // 1 + 1, where the carry comes from

    string row = "<span class='num'>▶ row 0</span><span class='bits' role='img' aria-label='" + toBits(FIRST_LINE, 8) + "'>";
    for (int bit = 7; bit >= 0; bit--) {
        bool on = (FIRST_LINE >> bit) & 1;
        row += string(bit == 3 ? "<i></i>" : "") + "<i class='bit still" + (on ? " on" : "") + "'>" + (on ? "1" : "0") + "</i>";
    }
    row += "</span>";

    setHtml("finale-layers",
        "<span class='wire-loop' aria-hidden='true'><i></i><i></i><i></i></span><ol>" +
        layer(0, 0, "You typed", "<code>x = x + 1</code>", "just letters") +
        layer(1, 6, "Your compiler", strip(FIRST_LINE, true), "it looked for 43 and 49") +
        layer(2, 5, "Your program", row, "one row of switches") +
        layer(3, 4, "Your machine", "<code>" + to_string(w.left) + " + " + to_string(w.right) + "</code>", "KEEP let the 5 in") +
        layer(4, 3, "Your adder", lamps(w.sum) + "<code>" + to_string(w.sum) + "</code>", "the answer, in lamps") +
        layer(5, 2, "Your gates", "AND" + lampIcon(last.carryOut) + "XOR" + lampIcon(last.digit), "1 + 1, so carry a 1") +
        layer(6, 1, "Your relays", "<span class='click'><img src='art/relay-2.png' alt='' width='48' height='48'><img src='art/relay.png' alt='A relay, switched on' width='48' height='48'></span>", "a wire flips a switch") +
        layer(7, 0, "A rock", blinking("pebble-wow", 96, "Pebble") + "<b class='bubble'>That's me!</b>") + "</ol>");
}

static void runFinale() {
    drawFinale();  // redraw it so the animations start again
    setClass("finale-layers", "on", true);
    int newX = tick({OLD_X, 0}, {FIRST_LINE}).next.x;
    if (lessMotion()) playEnding(0, 0, 0, 0);
    else playEnding(LAYERS, 0.35, 0.5, POWER_TIME / 1000.0);
    setHtml("finale-x", "<i aria-hidden='true'>" + to_string(OLD_X) + "</i><b>" + to_string(newX) + "</b>");
    showAll("finale-stage");

    if (finaleTimer) emscripten_clear_timeout(finaleTimer);
    finaleTimer = emscripten_set_timeout([](void*) {
        finaleTimer = 0;
        goalDone("part-7");
        announce("x went from 5 to 6.");
    }, lessMotion() ? 0 : POWER_TIME, nullptr);
}

// the last line depends on which lights are on
void drawLights(bool wave) {
    static const char* PAGES[] = {"intro", "planet", "switches", "adding", "machine", "programs", "compiler", "ladder"};
    string lamps;
    std::vector<string> off;
    for (int part = 0; part < 8; part++) {
        string link = "<a href='#" + string(PAGES[part]) + "'";
        lamps += link + " style='--i:" + to_string(part) + "' class='" + (lightOn(part) ? "on" : "") + "' aria-label='Part " + to_string(part) + (lightOn(part) ? ", light on" : ", light off") + "'>" + to_string(part) + "</a>";
        if (!lightOn(part)) off.push_back(link + ">" + to_string(part) + "</a>");
    }
    setHtml("finale-lights", lamps);
    setClass("finale-lights", "unseen", !lightOn(7));
    if (!lightOn(7)) return;  // they haven't run the last line yet

    bool all = off.empty();
    string list;
    for (size_t i = 0; i < off.size(); i++) list += (i == 0 ? "" : i + 1 == off.size() ? " and " : ", ") + off[i];
    setHtml("finale-last", all ? "All 8 lights are on. You went from a rock to a compiler!"
                               : "You made it to the end! " + string(off.size() == 1 ? "Light " : "Lights ") + list + (off.size() == 1 ? " is" : " are") + " still off. Want to go back?");
    setClass("lights", "wave", all && wave);
    setClass("finale-lights", "wave", all && wave);
}

void ladderStart() {
    drawLadder();
    drawFinale();
}

void ladderAction(const string& what, int) {
    if (what == "ask" && answered < (int)RUNGS.size()) {
        answered++;
        drawLadder();
        playAnswer(answered - 1);
        catchFocus(answered < (int)RUNGS.size() ? "rung-" + to_string(answered) : "ladder-answer");
        if (answered == (int)RUNGS.size() && !lessMotion()) playTower(0.8, 0.4);  // same timing as .built in style.css
    }
    if (what == "finale") runFinale();
}
