#include "runner.h"
#include "draw.h"
#include "page.h"
#include "sound.h"
#include <emscripten.h>
#include <emscripten/eventloop.h>

using std::string;
using std::to_string;

Runner::Runner(string name, bool editable) : name(name), editable(editable) {}

void Runner::load(const std::vector<int>& newProgram) {
    program = newProgram;
    reset();
}

void Runner::setEditable(bool yes) {
    editable = yes;
    draw();
}

void Runner::setStatus(const string& text) {
    status = text;
    setText(name + "-status", text);
}
void Runner::askToRun(bool yes) { setClass(name + "-run", "ready", yes); }

void Runner::reset() {
    stop();
    askToRun(false);
    state = State();
    output.clear();
    rolled = "";
    ticks = doneRow = 0;
    saidForever = false;
    setStatus("Ready.");
    draw();
}

void Runner::stop() {
    if (timer) emscripten_clear_timeout(timer);
    timer = 0;
    setText(name + "-run", "Run");
}

// why it stopped, starting with x going round if that's what did it
string Runner::ending() const {
    if (doneRow < (int)program.size() && state.row > doneRow + 1) return "It jumped past the last row, so it stopped.";
    if (rolled.empty()) return "Out of rows, so it stopped.";
    bool landedOnZero = rolled.find("landed on 0.") != string::npos;
    if (landedOnZero && state.x == 0 && program[doneRow] & JUMP) return rolled + " So JUMP didn't go back, and it ran out of rows.";
    return rolled + " Later it ran out of rows, so it stopped.";
}

void Runner::step() {
    doneRow = state.row;
    string round = rollNote(state.x, program[state.row]);
    if (!round.empty()) rolled = round;

    Tick t = tick(state, program);
    state = t.next;
    ticks++;
    drewNow = t.shown;
    if (t.shown) {
        output.push_back(state.x);
        playBar(state.x);
    }

    // let an endless program run for a bit before saying so
    bool sayForever = forever && (output.size() >= 16 || ticks >= 40);
    if (finished()) {
        stop();
        setStatus(ending());
    } else if (sayForever) {
        setStatus(to_string(ticks) + " rows and still going. " + (ticks < 100 ? "Press Pause when you've seen enough." : "It can't get bored, so press Pause."));
    } else {
        setStatus("Doing row " + to_string(pointAtDone ? doneRow : state.row) + ".");
    }
    draw();
    drewNow = false;

    if (finished() && onStop) onStop();
    if (sayForever && !saidForever) {
        saidForever = true;
        if (onForever) onForever();
    }
}

void Runner::keepGoing() {
    timer = 0;
    step();
    if (finished()) return;
    // slow at first, so you can follow the pointer
    int wait = ticks < 6 || lessMotion() ? firstWait : 140;
    timer = emscripten_set_timeout([](void* runner) { static_cast<Runner*>(runner)->keepGoing(); }, wait, this);
}

void Runner::action(const string& what, int n) {
    if (what == "reset") return reset();
    if (what == "torun") return moveFocus(name + "-run");
    if (what == "early") {
        if (!editable && !timer && onEarly) onEarly();
        return;
    }

    if (what == "bit") {  // n = row * 8 + switch
        if (!editable) return;
        program[n / 8] ^= 1 << (n % 8);
        reset();
        setStatus("Press Run to try it.");
        askToRun(true);
        if (onEdit) onEdit(n / 8);
        return;
    }

    if (program.empty()) return;
    if (what == "run" && timer) {
        if (emscripten_get_now() - startedAt < 400) return;  // a double click on Run shouldn't pause it
        stop();
        return setStatus("Paused." + (rolled.empty() ? "" : " " + rolled));
    }
    if (finished()) reset();
    askToRun(false);
    forever = runAll(program).forever;
    if (onRun) onRun();

    if (what == "step") {
        stop();
        int row = state.row;
        step();  // for screen readers
        announce("Row " + to_string(row) + ": " + describe(program[row]) + ". x is " + to_string(state.x) + ".");
    } else if (what == "run") {
        startedAt = emscripten_get_now();
        setText(name + "-run", "Pause");
        keepGoing();
    }
}

void Runner::draw() {
    string html = "<div class='line head' aria-hidden='true'><span></span><span>row</span><span class='bits'>"
                  "<span class='over'>what to do</span><i></i><span class='over'>the number</span>";
    for (int i = 0; i < 8; i++)
        html += string(i == 4 ? "<i></i>" : "") + "<span>" + (i == 0 && !jumpKnown ? "?" : SWITCH_NAMES[i]) + "</span>";
    html += string("</span>") + (showHex ? "<span class='hex'>hex</span>" : "") + "<span class='does'>what it does</span></div>";

    int pointer = pointAtDone ? doneRow : state.row;
    for (int row = 0; row < (int)program.size(); row++) {
        html += string("<div class='line") + (row == pointer ? " now" : "") + "'><span class='pointer' aria-hidden='true'>▶</span><span class='num'>" + to_string(row) + "</span><span class='bits'" + (!editable && onEarly ? " data-do='" + name + ".early'" : "") + ">";
        for (int bit = 7; bit >= 0; bit--) {
            bool on = (program[row] >> bit) & 1;
            if (bit == 3) html += "<i></i>";
            if (bit == 7 && !jumpKnown) html += lockedBit();
            else html += editable
                ? bitButton(on, "Row " + to_string(row) + ", " + SWITCH_NAMES[7 - bit], name + ".bit", row * 8 + bit)
                : string("<i class='bit still") + (on ? " on" : "") + "'>" + (on ? "1" : "0") + "</i>";
        }
        html += "</span>" + (showHex ? "<b class='hex'>" + toHex(program[row]) + "</b>" : "") + "<span class='does'>" + describe(program[row]) + "</span>";
        // skip link, because Run can be 32 Tabs away
        if (editable) html += "<button type='button' class='to-run' data-do='" + name + ".torun' data-n='" + to_string(row) + "'>Go to Run</button>";
        html += "</div>";
    }
    setHtml(name + "-rows", html + lastLine);
    setHtml(name + "-x", lamps(state.x) + "<output aria-live='off'>" + to_string(state.x) + "</output>");
    setHtml(name + "-screen", screen(output, drewNow));
    string bars;
    for (int bar : output) bars += (bars.empty() ? "Bars on the screen: " : ", ") + to_string(bar);
    setLabel(name + "-screen", bars.empty() ? "The screen is empty" : bars);
    if (onChange) onChange();
}
