// A click on data-do="adding.digit" goes to onAction, which sends "digit"
// to the adding part.
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <emscripten.h>
#include <set>

using std::string;
using std::to_string;

static std::set<string> done;
static std::set<string> saved;  // lights from last time, finishing those parts again still gets sparks

bool lightOn(int part) { return done.count("part-" + to_string(part)); }

static void turnOnLight(int part) {
    static const char* NAMES[] = {"Introduction", "The planet", "Switches", "Adding", "The machine", "Programs", "The first compiler", "Who compiled the compiler?"};
    setClass("light-" + to_string(part), "on", true);
    setLabel("light-" + to_string(part), "Part " + to_string(part) + ": " + NAMES[part] + ", light on");
}

bool goalDone(const string& id) {
    if (!done.insert(id).second && !saved.erase(id)) return false;
    if (id.substr(0, 5) == "part-") {
        // the box in each part that gets the sparks
        static const char* BOXES[] = {"intro-job", "planet-job", "switches-job", "adder-job", "machine-job", "programs-job", "build-job", "finale-lights"};
        int part = id[5] - '0';
        turnOnLight(part);
        setClass(BOXES[part], "won", true);
        if (part < 7) playPart(part);  // the ending has its own sound
        drawLights(true);

        string lights;
        for (int i = 0; i < 8; i++) if (lightOn(i)) lights += to_string(i);
        remember("lights", lights);
        return true;
    }

    setClass(id, "done", true);
    playRight();
    return true;
}

// puts back the lights and buttons from last time, without sparks or sound
static void showSettings() {
    setPressed("sound-button", soundOn());
    setText("sound-state", soundOn() ? "on" : "off");
    setPressed("motion-button", lessMotion());
}

static void bringBack() {
    for (char c : recall("lights")) {
        if (c < '0' || c > '7') continue;
        string id = string("part-") + c;
        done.insert(id);
        saved.insert(id);
        turnOnLight(c - '0');
    }
    drawLights(false);

    if (recall("sound") == "on") setSound(true, true);
    string motion = recall("motion");  // what they picked here beats the computer's setting
    setLessMotion(motion.empty() ? computerWantsLessMotion() : motion == "less");
    showSettings();
}

static void pageAction(const string& what) {
    if (what == "sound") {
        setSound(!soundOn());
        remember("sound", soundOn() ? "on" : "off");
    }
    if (what == "motion") {
        setLessMotion(!lessMotion());
        remember("motion", lessMotion() ? "less" : "all");
    }
    if (what == "startagain" || what == "keep") {  // ask first
        setHidden("start-over", what == "startagain");
        setHidden("start-over-sure", what == "keep");
        catchFocus(what == "keep" ? "start-over" : "start-over-sure");
        if (what == "startagain") announce("This turns off every light. Are you sure?");
        return;
    }
    if (what == "reallystart") return startAgain();
    showSettings();
}

// switches and lamps click higher when they turn on
static void clickSound(const string& name, bool wasOn) {
    static const std::set<string> SWITCHES = {"planet.power", "switches.flip", "adding.count", "adding.top", "adding.bottom",
                                              "machine.bit", "programs.bit", "programs.hexbit", "compiler.bit"};
    if (SWITCHES.count(name)) playSwitch(!wasOn);
    else playTap();
}

extern "C" EMSCRIPTEN_KEEPALIVE void onAction(const char* name, int n, bool wasOn) {
    string full = name;
    clickSound(full, wasOn);
    size_t dot = full.find('.');
    string part = full.substr(0, dot);
    string what = full.substr(dot + 1);

    if (part == "page") pageAction(what);
    else if (part == "intro") introAction(what, n);
    else if (part == "planet") planetAction(what, n);
    else if (part == "switches") switchesAction(what, n);
    else if (part == "adding") addingAction(what, n);
    else if (part == "machine") machineAction(what, n);
    else if (part == "programs") programsAction(what, n);
    else if (part == "compiler") compilerAction(what, n);
    else if (part == "ladder") ladderAction(what, n);
    else if (part == "editor") editorAction(what, n);
}

extern "C" EMSCRIPTEN_KEEPALIVE void onTyping(const char* name, const char* text) {
    string box = name;
    if (box == "intro.line") introTyping(text);
    else if (box == "compiler.letters") compilerTyping(text);
    else if (box == "editor.code") editorTyping(text);
}

int main() {
    introStart();
    planetStart();
    switchesStart();
    addingStart();
    machineStart();
    programsStart();
    compilerStart();
    ladderStart();
    editorStart();
    startListening();
    bringBack();
    keepPlace();
}
