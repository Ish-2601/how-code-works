#include "draw.h"
#include "machine.h"

using std::string;
using std::to_string;

string bitButton(bool on, const string& label, const string& action, int n) {
    return "<button type='button' class='bit' aria-pressed='" + string(on ? "true" : "false") +
           "' aria-label='" + label + "' data-do='" + action + "' data-n='" + to_string(n) + "'>" +
           (on ? "1" : "0") + "</button>";
}

string choiceButton(const string& text, bool chosen, const string& action, int n) {
    return "<button type='button' class='choice' aria-pressed='" + string(chosen ? "true" : "false") +
           "' data-do='" + action + "' data-n='" + to_string(n) + "'>" + text + "</button>";
}

string jobBox(int step, int steps, const string& said, const string& job, const string& more, bool wrong) {
    bool done = step > steps || job.empty();
    string html = "<div class='job-top'><span class='dots' role='img' aria-label='" +
                  (step > steps ? string("All steps done") : "Step " + to_string(step) + " of " + to_string(steps)) + "'>";
    for (int i = 1; i <= steps; i++) html += i <= step ? "<i class='on'></i>" : "<i></i>";
    html += "</span>";
    if (!said.empty())
        html += string("<p class='said") + (wrong ? " wrong" : done ? " done" : "") + "'>" + (done && !wrong ? "✓ " : "") + said + "</p>";
    html += "</div>";
    if (!job.empty()) html += "<p class='todo'>" + job + "</p>";
    if (!more.empty()) html += string("<p class='more") + (wrong ? " waits" : "") + "'>" + more + "</p>";
    return done ? "<div class='job-done'>" + html + "</div>" : html;
}

static string frame(const string& picture, int n, int size, const string& alt, const string& style) {
    return "<img " + style + " src='art/" + picture + (n ? "-" + to_string(n + 1) : "") + ".png' alt='" + (n ? "" : alt) +
           "' width='" + to_string(size) + "' height='" + to_string(size) + "'>";
}

string loop(const string& picture, int frames, int size, const string& alt, const string& seconds, int times) {
    string html = "<span class='loop of-" + to_string(frames) + "' style='--of:" + to_string(frames) + "; --time:" + seconds + "; --times:" + to_string(times) + "'>";
    for (int i = 0; i < frames; i++) html += frame(picture, i, size, alt, "class='frame' style='--i:" + to_string(i) + "'");
    return html + "</span>";
}

string blinking(const string& picture, int size, const string& alt) {
    return "<span class='loop'>" + frame(picture, 0, size, alt, "class='eyes-open'") + frame(picture, 1, size, "", "class='eyes-shut'") + "</span>";
}

string strip(int instruction, bool small) {
    string bits = toBits(instruction, 8);
    string html = string("<span class='strip") + (small ? " small" : "") + "' role='img' aria-label='" + bits.substr(0, 4) + " " + bits.substr(4) + "'>";
    for (int i = 0; i < 8; i++) html += string(i == 4 ? "<i></i>" : "") + "<b>" + bits[i] + "</b>";
    return html + "</span>";
}

string lockedBit() { return "<span class='bit locked' role='img' aria-label='A switch for later'>0</span>"; }

string lampIcon(bool on, bool digit) {
    string html = string("<i class='lamp") + (on ? " on" : "") + "'";
    if (digit) return html + ">" + (on ? "1" : "0") + "</i>";
    return html + " role='img' aria-label='lamp " + (on ? "on" : "off") + "'></i>";
}

string lamps(int number, int size) {
    string html = "<span class='lamps' role='img' aria-label='" + toBits(number, size) + "'>";
    for (char bit : toBits(number, size))
        html += string("<i class='lamp") + (bit == '1' ? " on" : "") + "'>" + bit + "</i>";
    return html + "</span>";
}

string screen(const std::vector<int>& values, bool isNew) {
    const size_t WIDTH = 32;
    const size_t ROOMY = 12;  // after this many, only label the first and last
    size_t first = values.size() > WIDTH ? values.size() - WIDTH : 0;
    string html;
    for (size_t i = first; i < values.size(); i++) {
        string v = to_string(values[i]);
        bool label = values.size() <= ROOMY || i == first || i == values.size() - 1;
        html += string("<i") + (isNew && i == values.size() - 1 ? " class='new'" : "") + " style='--v:" + v + "'>" + (label ? "<b>" + v + "</b>" : "") + "</i>";
    }
    return html;
}

string wire(const string& path, bool on, bool flowing) {
    string html = "<path class='casing' d='" + path + "'/><path class='core" + (on ? " on" : "") + "' d='" + path + "'/>";
    if (flowing) html += "<path class='flow' d='" + path + "'/>";
    return html;
}

string svgText(int x, int y, const string& text, const string& style) {
    return "<text x='" + to_string(x) + "' y='" + to_string(y) + "' text-anchor='middle' class='" + style + "'>" + text + "</text>";
}
