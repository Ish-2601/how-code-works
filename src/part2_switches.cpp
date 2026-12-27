// Part 2: two switches and a lamp, wired three ways
#include "draw.h"
#include "machine.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <set>

using std::string;
using std::to_string;

static const string NAMES[3] = {"AND", "OR", "XOR"};
static const Gate GATES[3] = {Gate::AND, Gate::OR, Gate::XOR};
static const string LEARNED[3] = {
    "The lamp needs A <strong>and</strong> B. That's called AND.",
    "A <strong>or</strong> B is enough. That's OR.",
    "The wires cross, so the lamp only lights when A and B are different. That's XOR. Say \"ex-or\".",
};

static int wiring = 0;
static int A = 0, B = 0;
static std::set<int> tried[3];  // which of the four ways you've seen, for each wiring

static string pin(int x, int y) {
    return "<circle class='pin' cx='" + to_string(x) + "' cy='" + to_string(y) + "' r='7'/>";
}

// makes part of the drawing clickable, n is 0 for A and 1 for B
static string clickable(int n, int x, int y, int w, int h, const string& inside) {
    return "<g class='arm' data-do='switches.flip' data-n='" + to_string(n) + "' aria-pressed='" + ((n ? B : A) ? "true" : "false") + "'><rect x='" + to_string(x) + "' y='" + to_string(y) +
           "' width='" + to_string(w) + "' height='" + to_string(h) + "' fill='transparent'/>" + inside + "</g>";
}

// the arm of a switch, its far end lifts when it's open
static string arm(int n, int x, int y, bool closed, bool power) {
    string end = closed ? to_string(x + 70) + " " + to_string(y) : to_string(x + 60) + " " + to_string(y - 34);
    string line = wire("M" + to_string(x) + " " + to_string(y) + "L" + end, power);
    return clickable(n, x - 14, y - 48, 98, 76, line + pin(x, y) + pin(x + 70, y));
}

static string circuit() {
    bool lit = runGate(GATES[wiring], A, B);
    string s = wire("M520 140V220H60V150", lit, lit);  // back to the battery

    if (wiring == 0) {
        s += wire("M60 100H150", true, lit) + wire("M220 100H300", A, lit) + wire("M370 100H480", lit, lit);
        s += arm(0, 150, 100, A, true) + arm(1, 300, 100, B, A);
        s += svgText(185, 145, "A") + svgText(335, 145, "B");
    } else if (wiring == 1) {
        s += wire("M60 100H140V60H220", true, A) + wire("M140 100V150H220", true, B);
        s += wire("M290 150H390V100", lit, B) + wire("M290 60H390V100", lit, A) + wire("M390 100H480", lit, lit);
        s += arm(0, 220, 60, A, true) + arm(1, 220, 150, B, true);
        s += svgText(255, 97, "A") + svgText(255, 187, "B");
    } else {
        // Up is on. The two wires between the switches cross, so they only touch
        // the same one when one is up and the other is down.
        const string ON_TO_OFF = "M200 60H222L318 150H340", OFF_TO_ON = "M200 150H222L318 60H340";
        s += wire("M60 100H140", true, lit) + wire("M400 100H480", lit, lit);
        s += wire(ON_TO_OFF, A, lit && A);
        s += "<path class='bridge' d='M250 123.75L290 86.25'/>";  // gap in the wire that goes behind
        s += wire(OFF_TO_ON, !A, lit && !A);
        s += clickable(0, 126, 40, 88, 130, wire(string("M140 100L200 ") + (A ? "60" : "150"), true, lit));
        s += clickable(1, 326, 40, 88, 130, wire(string("M400 100L340 ") + (B ? "60" : "150"), lit, lit));
        s += pin(140, 100) + pin(400, 100) + pin(200, 60) + pin(200, 150) + pin(340, 60) + pin(340, 150);
        s += svgText(140, 145, "A") + svgText(400, 145, "B");
        for (int side : {200, 340}) s += svgText(side, 40, "on", "svg-small") + svgText(side, 183, "off", "svg-small");
    }

    // battery
    s += "<rect class='part' x='38' y='84' width='44' height='72' rx='5'/><rect class='part' x='50' y='74' width='20' height='10'/>";
    s += svgText(60, 112, "+") + svgText(60, 148, "−");
    // lamp
    s += svgText(476, 170, "lamp", "svg-small");
    s += string("<circle class='bulb") + (lit ? " on" : "") + "' cx='520' cy='100' r='40'/>";
    if (lit)
        for (int angle : {-60, -20, 20, 60})
            s += "<path class='ray' d='M520 48V30' transform='rotate(" + to_string(angle) + " 520 100)'/>";
    return s;
}

static string powerButton(const string& name, bool on, int n) {
    return "<button type='button' aria-pressed='" + string(on ? "true" : "false") + "' data-do='switches.flip' data-n='" +
           to_string(n) + "'>" + name + " is " + (on ? "on" : "off") + "</button>";
}

static int left(int gate) { return 4 - (int)tried[gate].size(); }

// next wiring that isn't finished, or -1
static int nextWiring() {
    for (int g = 0; g < 3; g++)
        if (left(g)) return g;
    return -1;
}

static void drawJob() {
    int finished = 0;
    for (int g = 0; g < 3; g++) finished += !left(g);

    if (left(wiring))
        setHtml("switches-job", jobBox(finished + 1, 3, "", "Click A and B. Try all four ways.",
                                       wiring == 2 ? "Up is on and down is off. Look where the two wires cross." : ""));
    else if (nextWiring() >= 0)
        setHtml("switches-job", jobBox(finished + 1, 3, LEARNED[wiring], "Now pick " + NAMES[nextWiring()] + "."));
    else
        setHtml("switches-job", jobBox(4, 3, LEARNED[wiring], ""));

    // the last one is easy to miss, so say which it is
    string last;
    for (int i = 0; i < 4 && left(wiring) == 1; i++)
        if (!tried[wiring].count(i)) last = string("One left: A ") + (i >> 1 ? "on" : "off") + ", B " + (i & 1 ? "on" : "off") + ".";
    setText("switches-note", last);
}

static void draw() {
    tried[wiring].insert(A * 2 + B);
    setHtml("switches-circuit", circuit());
    setHtml("switches-buttons", powerButton("A", A, 0) + powerButton("B", B, 1));

    string choices, heads;
    for (int g = 0; g < 3; g++) {
        choices += choiceButton(NAMES[g], g == wiring, "switches.wiring", g);
        heads += string("<th") + (g == wiring ? " class='hl'" : "") + ">" + NAMES[g] + "</th>";
    }
    setHtml("switches-wirings", choices);

    string rows;
    for (int i = 0; i < 4; i++) {
        int a = i >> 1, b = i & 1;
        bool now = a == A && b == B;
        string style = now ? "<td class='hl'>" : "<td>";
        rows += string("<tr") + (now ? " class='now'" : "") + ">" + style + (a ? "on" : "off") + "</td>" + style + (b ? "on" : "off") + "</td>";
        for (int g = 0; g < 3; g++)
            rows += string("<td") + (g == wiring ? " class='hl'" : "") + ">" +
                    (tried[g].count(i) ? lampIcon(runGate(GATES[g], a, b), false) : "<span class='unknown'>?</span>") + "</td>";
        rows += "</tr>";
    }
    setHtml("switches-table", "<thead><tr><th>A</th><th>B</th>" + heads + "</tr></thead><tbody>" + rows + "</tbody>");

    drawJob();
    if (nextWiring() < 0) goalDone("part-2");
}

void switchesStart() { draw(); }

void switchesAction(const string& what, int n) {
    if (what == "flip" && n == 0) A = !A;
    if (what == "flip" && n == 1) B = !B;
    if (what == "wiring") wiring = n;
    bool wasLeft = left(wiring);
    draw();
    announce(runGate(GATES[wiring], A, B) ? "The lamp is on." : "The lamp is off.");
    if (wasLeft && !left(wiring) && nextWiring() >= 0) playRight();  // the last one turns the light on instead
}
