// "Your turn": write a program and watch each line go through every layer.
#include "compiler.h"
#include "draw.h"
#include "page.h"
#include "parts.h"
#include "runner.h"
#include <algorithm>

using std::string;
using std::to_string;

static const string EXAMPLES[4] = {
    "int x = 9;\ndo {\n  show(x);\n  x = x - 1;\n} while (x != 0);",
    "int x = 1;\ndo {\n  show(x);\n  x = x + 6;\n} while (x != 0);",
    "int x = 2;\nshow(x);\nx = x + 3;\nshow(x);\nx = x + 3;\nshow(x);\n// now go back down",
    "int x = 9;\ndo {\n  shwo(x);\n  x = x - 1;\n} while (x != 0);",
};
static const int HALF_A_MOUNTAIN = 2;

static string code;
static Compiled compiled;
static bool judged = false;  // is it meant to be a mountain? Stairs and Zigzag aren't until they're edited
static Runner runner("editor", false);

static std::vector<string> splitLines(const string& text) {
    std::vector<string> lines(1);
    for (char c : text) {
        if (c == '\n') lines.push_back("");
        else lines.back() += c;
    }
    return lines;
}

static bool rowReady() { return runner.state.row < (int)compiled.rows.size(); }

static string layer(const string& name, const string& value) {
    return "<li><span>" + name + "</span><code>" + value + "</code></li>";
}

// line numbers on the left, plain words on the right
static void drawSides(const std::vector<string>& lines, int running) {
    string numbers, words;
    for (int i = 1; i <= (int)lines.size(); i++) {
        string style = i == compiled.errorLine ? "bad" : i == running ? "now" : "";
        numbers += "<span class='" + style + "'>" + to_string(i) + "</span>";
        words += "<li class='" + style + "'>" + explainLine(lines[i - 1]) + "</li>";
    }
    setHtml("editor-gutter", numbers);
    setHtml("editor-words", words);
    setRows("editor-code", std::max(8, (int)lines.size()));
}

// the next row, going through each layer
static void drawLayers() {
    std::vector<string> lines = splitLines(code);
    int running = rowReady() ? compiled.rows[runner.state.row].line : 0;
    drawSides(lines, running);

    if (!running) {
        setHtml("editor-layers", compiled.errorLine
            ? "<li><span>The compiler is stuck, so nothing below it can happen.</span></li>"
            : "<li><span>The program has ended. Press Run or Step to go again.</span></li>");
        return;
    }

    string text = lines[running - 1];
    text.erase(0, text.find_first_not_of(" \t"));
    string numbers;
    for (unsigned char c : text.substr(0, 18)) numbers += to_string((int)c) + " ";
    if (text.size() > 18) numbers += "...";

    int x = runner.state.x;
    int instruction = compiled.rows[runner.state.row].instruction;
    Wires w = readWires(x, instruction);
    string adder, result;
    if (w.jump) {
        adder = "not used for a jump";
        result = x != 0 ? "x isn't 0, so go to row " + to_string(w.number) : "x is 0, so leave the loop";
    } else {
        adder = toBits(w.left, 4) + " + " + toBits(w.right, 4) + (w.flip ? " + 1" : "") + " = " + toBits(w.sum, 4);
        result = w.show ? "draw " + to_string(w.sum) + " on the screen" : "x becomes " + to_string(w.sum);
    }

    setHtml("editor-layers", layer("The line", escapeHtml(text)) + layer("Letters are numbers", numbers) +
                             "<li><span>The compiler made</span>" + lamps(instruction, 8) + "</li>" +
                             layer("The adder does", adder) + layer("So", result));
}

// mountain challenge
static void sayMountain(const string& text) { setText("editor-mountain", text); }

static void judgeMountain() {
    Outcome result = runAll(runner.program, 300);
    string problem = mountainProblem(result.output, result.forever);
    if (problem.empty()) goalDone("goal-mountain");
    if (judged) sayMountain(problem.empty() ? "That's a mountain!" : "Not a mountain yet. " + problem);
}

static void compileEditor() {
    compiled = compile(code);
    if (compiled.errorLine)
        setText("editor-note", "Line " + to_string(compiled.errorLine) + ": " + compiled.error);
    else
        setText("editor-note", "Compiled into " + to_string(compiled.rows.size()) + (compiled.rows.size() == 1 ? " row." : " rows."));
    setClass("editor-note", "bad", compiled.errorLine != 0);
    sayMountain("");
    runner.load(compiled.instructions());  // redraws the layers too
    if (compiled.errorLine) runner.setStatus("");  // not ready yet
}

static void loadExample(int n) {
    code = EXAMPLES[n];
    for (int i = 0; i < 4; i++) setPressed("example-" + to_string(i), i == n);
    judged = n == HALF_A_MOUNTAIN;
    setValue("editor-code", code);
    compileEditor();
}

void editorStart() {
    runner.onChange = drawLayers;
    // this changes on every row, so only the last one gets read out
    runner.onStop = runner.onForever = [] {
        judgeMountain();
        announce(runner.status);
    };
    loadExample(0);
}

void editorTyping(const string& text) {
    code = text;
    judged = true;
    compileEditor();
}

void editorAction(const string& what, int n) {
    if (what == "example") return loadExample(n);
    if (compiled.errorLine) {
        runner.setStatus("Nothing to run yet. Fix line " + to_string(compiled.errorLine) + " first, the red one.");
        return announce(runner.status);
    }
    runner.action(what, n);
}
