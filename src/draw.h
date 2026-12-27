// HTML snippets shared by several parts
#pragma once
#include <string>
#include <vector>

// clickable switch, sends `action` and `n` to onAction
std::string bitButton(bool on, const std::string& label, const std::string& action, int n);

// one of several choices, filled in when it's chosen
std::string choiceButton(const std::string& text, bool chosen, const std::string& action, int n);

// The box at the top of each stage: what just happened, then what to do next.
// `said` goes red if `wrong`. An empty `job` means there's nothing left to do.
// All of these can hold HTML, so escapeHtml anything the reader typed.
std::string jobBox(int step, int steps, const std::string& said, const std::string& job,
                   const std::string& more = "", bool wrong = false);

// animated picture: art/name.png, art/name-2.png and so on
// `seconds` is one loop, `times` is how many loops before it stops
std::string loop(const std::string& picture, int frames, int size, const std::string& alt, const std::string& seconds, int times);
// Pebble, with blinking
std::string blinking(const std::string& picture, int size, const std::string& alt);

// paper strip with an instruction on it (never yellow, ink has no power in it)
std::string strip(int instruction, bool small = false);

// a switch that isn't unlocked yet
std::string lockedBit();

std::string lampIcon(bool on, bool digit = true);
std::string lamps(int number, int size = 4);
std::string screen(const std::vector<int>& values, bool isNew = false);  // if the last one is new, it grows
std::string wire(const std::string& path, bool on, bool flowing = false);
std::string svgText(int x, int y, const std::string& text, const std::string& style = "svg-strong");
