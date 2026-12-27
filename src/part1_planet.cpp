// Part 1: mix fire, water and rock until you get a relay
#include "draw.h"
#include "page.h"
#include "parts.h"
#include "sound.h"
#include <set>
#include <vector>

using std::string;
using std::to_string;

enum Thing { FIRE, WATER, ROCK, COPPER, SAND, WIRE, BATTERY, MAGNET, RELAY, SILICON, TRANSISTOR, THING_COUNT };

// `picture` is the file name in art/
struct ThingInfo { string name, picture, when, story; };
static const ThingInfo THINGS[THING_COUNT] = {
    {"Fire", "fire", "", ""},
    {"Water", "water", "", ""},
    {"Rock", "rock", "", ""},
    {"Copper", "copper", "About 7,000 years ago", "Get some green rocks hot enough and copper comes out."},
    {"Sand", "sand", "Long before people", "Waves and rivers grind rock into sand. A lot of it is quartz, which will matter later."},
    {"Wire", "wire", "Thousands of years ago", "Heat copper, then hammer it thin. Electricity loves it."},
    {"Battery", "battery", "1800", "Two metals and salty wet cloth. It pushes electricity through a wire."},
    {"Electromagnet", "magnet", "1820s", "A magnet that only works while electricity runs through it."},
    {"Relay", "relay", "1830s", "A magnet that pulls a switch shut."},
    {"Silicon", "silicon", "1824", "Sand is silicon stuck to oxygen. Today we bake it with carbon, hotter than lava, to get the silicon out."},
    {"Transistor", "transistor", "1947", "A switch with no moving parts. A little electricity on one leg flips it. The first used germanium. In 1954 came silicon, with a tiny pinch of something else mixed in."},
};

// Hints use the first one you can make, so the shortest way to a relay goes first.
struct Recipe { Thing a, b, makes; };
static const std::vector<Recipe> RECIPES = {
    {ROCK, FIRE, COPPER},
    {COPPER, WATER, BATTERY},
    {COPPER, BATTERY, MAGNET},
    {MAGNET, COPPER, RELAY},

    // then the shortest way to a transistor
    {ROCK, WATER, SAND},
    {SAND, FIRE, SILICON},
    {SILICON, BATTERY, TRANSISTOR},
    {COPPER, FIRE, WIRE},

    // other ways to make the same things
    {WIRE, BATTERY, MAGNET}, {MAGNET, WIRE, RELAY}, {SILICON, WIRE, TRANSISTOR},
};

static std::set<int> found = {FIRE, WATER, ROCK};
static int held = -1;  // first thing you picked, or -1
static int misses = 0;          // mixes in a row that made nothing new
static int hintsHere = 0;  // hints since the last new thing
static bool relayPower = false;
static bool powerSent = false;
static bool demoShowing = false;
static int justMade = -1;  // so its tile can pop

static string picture(int thing, bool off = false) {
    return "<img src='art/" + THINGS[thing].picture + (off ? "-2" : "") + ".png' alt='' width='96' height='96'>";
}

// animated versions for the big card, they stop after a few loops
static string cardPicture(int thing) {
    if (thing == FIRE) return loop("fire", 4, 96, "", "0.48s", 6);
    if (thing == MAGNET) return loop("magnet", 2, 96, "", "1.8s", 2);
    if (thing == TRANSISTOR) return loop("transistor", 3, 96, "", "2.1s", 2);
    return picture(thing, thing == RELAY && !relayPower);
}

// the two slots on the workbench, -1 = empty
static string pair(int a, int b) {
    auto place = [](int thing) { return thing < 0 ? string("<span class='place-for'>?</span>") : picture(thing, thing == RELAY && !relayPower); };
    return "<div class='mix' aria-hidden='true'>" + place(a) + "<b>+</b>" + place(b) + "</div>";
}

static void drawShelf() {
    string html;
    for (int i = 0; i < THING_COUNT; i++) {
        if (found.count(i))
            html += "<button type='button' class='thing" + string(i == justMade ? " new" : "") + "' data-do='planet.pick' data-n='" + to_string(i) +
                    "' aria-pressed='" + (held == i ? "true" : "false") + "'>" + picture(i, i == RELAY && !relayPower) +
                    "<span>" + THINGS[i].name + "</span></button>";
        else
            html += "<div class='thing unknown' role='img' aria-label='Not found yet'>?</div>";
    }
    // the hint goes last so the grid is always full
    html += "<button type='button' class='thing hint' data-do='planet.hint'>Give me a hint</button>";
    setHtml("planet-shelf", html);
    justMade = -1;
}

static void drawJob() {
    setClass("planet-end", "unseen", !powerSent);  // would give the answer away
    setClass("planet-end", "fades", powerSent);
    if (!found.count(RELAY))
        setHtml("planet-job", jobBox(1, 2, "", "Make a switch that flips without a hand touching it.",
                                     "Then switches could flip other switches, much faster than fingers can."));
    else if (!powerSent)
        setHtml("planet-job", jobBox(2, 2, demoShowing ? "That's it!" : "", "Press Send power.",
                                     demoShowing ? "" : "Click the Relay to see its button."));
    else
        setHtml("planet-job", jobBox(3, 2, "One wire just flipped a switch for another wire. No hand touched it.", "",
                                     found.size() < THING_COUNT ? "That's this part done. Any ? tile left is a bonus." : ""));
}

// Two separate wires. The left one powers a magnet, and the magnet pulls
// the switch in the right one shut.
static string relayDemo(bool power) {
    string on = power ? " on" : "";
    string s = "<svg class='relay-demo' viewBox='0 0 360 170' role='img' aria-label='" +
               string(power ? "Wire 1 has power, so the magnet pulls the switch in wire 2 shut. The lamp is on."
                            : "Two wires that don&#39;t touch. Wire 1 goes to a magnet. Wire 2 has an open switch and a lamp. The lamp is off.") + "'>";
    // wire 1: battery and magnet
    s += wire("M38 60V32H142V145H38V110", power, power);
    s += "<rect class='part' x='22' y='58' width='32' height='54' rx='4'/><rect class='part' x='30' y='50' width='16' height='8'/>";
    s += "<rect class='part" + on + "' x='122' y='52' width='40' height='74' rx='4'/>";
    for (int y = 64; y <= 114; y += 10)  // the coil
        s += "<path class='turn' d='M122 " + to_string(y + 3) + "L162 " + to_string(y - 3) + "'/>";
    // wire 2: battery, switch and lamp
    s += wire("M206 120V145H318V108", power, power) + wire("M318 68V32H206V56", power, power);
    s += "<rect class='part' x='234' y='130' width='54' height='30' rx='4'/><rect class='part' x='288' y='137' width='8' height='16'/>";
    s += wire(power ? "M206 120V58" : "M206 120L240 66", power);
    s += "<circle class='pin' cx='206' cy='56' r='6'/><circle class='pin' cx='206' cy='120' r='6'/>";
    if (power) s += "<path class='pull' d='M192 80H174M180 74L173 80L180 86M192 98H174M180 92L173 98L180 104'/>";
    s += "<circle class='bulb" + on + "' cx='318' cy='88' r='21'/>";
    s += svgText(90, 20, "wire 1", "svg-small") + svgText(262, 20, "wire 2", "svg-small") + svgText(38, 90, "+", "svg-strong") +
         svgText(261, 151, "+", "svg-strong") + svgText(142, 165, "magnet", "svg-small") + svgText(274, 94, "lamp", "svg-small");
    return s + "</svg><button type='button' data-do='planet.power' aria-pressed='" + (power ? "true" : "false") + "'>Send power</button>";
}

// `top` is the HTML above the title
static void show(const string& top, const string& title, const string& when, const string& story, bool demo = false) {
    demoShowing = demo;
    setHtml("planet-card", top + "<h3>" + title + "</h3>" +
                           (when.empty() ? "" : "<p class='when'>" + when + "</p>") + "<p>" + story + "</p>" +
                           (demoShowing ? relayDemo(relayPower) : ""));
}

// the relay's card also gets its drawing
static void showThing(int thing, const string& title, const string& more = "") {
    show("<div class='card-picture" + string(thing == justMade ? " new" : "") + "'>" + cardPicture(thing) + "</div>",
         title, THINGS[thing].when, THINGS[thing].story + more, thing == RELAY);
}

// for when two things don't make anything
static string nothingHappens(int a, int b) {
    auto is = [&](int one, int two) { return (a == one && b == two) || (a == two && b == one); };
    if (is(FIRE, WATER)) return "Steam! That one gets its own revolution, but it won't help us here.";
    if (is(FIRE, FIRE)) return "Now you have more fire.";
    if (is(WATER, WATER)) return "A slightly bigger puddle.";
    if (is(ROCK, ROCK)) return "You made a sharp rock. Our ancestors made those for about 3 million years. Still not a computer.";
    if (is(SILICON, RELAY)) return "So close! Silicon can be a switch too, with no moving parts. But electricity needs a way in.";
    if (is(BATTERY, FIRE)) return "Please never do this.";
    if (a == b) return "Two of those is just two of those.";
    return "Nothing happens. Most experiments go like that.";
}

// first recipe you could make right now
static const Recipe* nextRecipe() {
    for (const Recipe& r : RECIPES)
        if (!found.count(r.makes) && found.count(r.a) && found.count(r.b)) return &r;
    return nullptr;
}

static string tellMe(const Recipe& r) { return "Try " + THINGS[r.a].name + " with " + THINGS[r.b].name + "."; }

static void combine(int a, int b) {
    string helpNow;  // three misses in a row and you get a hint anyway
    for (const Recipe& r : RECIPES) {
        if (!((r.a == a && r.b == b) || (r.a == b && r.b == a))) continue;
        const ThingInfo& thing = THINGS[r.makes];
        if (found.insert(r.makes).second) {
            misses = hintsHere = 0;
            justMade = r.makes;
            showThing(r.makes, "You made: " + thing.name);
            if (r.makes == RELAY) goalDone("part-1");  // its light has its own sound
            else playMade();
            if (r.makes == TRANSISTOR) goalDone("goal-transistor");
            setHidden("planet-more", found.size() == THING_COUNT);
            return;
        }
        if (++misses >= 3 && nextRecipe()) helpNow = " " + tellMe(*nextRecipe());
        return showThing(r.makes, thing.name + ", again", helpNow);
    }
    if (++misses >= 3 && nextRecipe()) helpNow = " " + tellMe(*nextRecipe());
    playWrong();
    show(pair(a, b), THINGS[a].name + " + " + THINGS[b].name, "", nothingHappens(a, b) + helpNow);
}

static void hint() {
    held = -1;
    if (found.count(RELAY) && !powerSent) return showThing(RELAY, "Relay");  // the next step is on its card
    const Recipe* next = nextRecipe();
    if (!next) return show("", "That's everything", "", "You went from rocks to a transistor. It took everyone else a lot longer.");
    show(pair(-1, -1), "Hint", "", ++hintsHere == 1 ? THINGS[next->a].name + " is one step away from something new." : tellMe(*next));
}

void planetStart() {
    drawShelf();
    drawJob();
    show(pair(-1, -1), "Your workbench", "", "Click two things to put them together.");
}

void planetAction(const string& what, int n) {
    if (what == "hint") hint();
    if (what == "power") {
        relayPower = !relayPower;
        powerSent = true;
        held = -1;
        showThing(RELAY, "Relay");
    }
    if (what == "pick") {
        if (n == RELAY && !powerSent) {  // they were told to click it, so always show the button
            held = -1;
            showThing(RELAY, "Relay");
        } else if (held < 0) {
            held = n;
            show(pair(n, -1), THINGS[n].name + " + ...", "", "And what else?");
        } else {
            int first = held;
            held = -1;
            combine(first, n);
        }
    }
    drawShelf();
    drawJob();
    // on phones the card is above the shelf, so it can be off the screen
    if (held < 0 && what != "power") showAbove(found.count(RELAY) && !powerSent ? "planet-job" : "planet-card");
}
