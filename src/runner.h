// The program list, with a pointer, x, a screen and Run/Step.
// Used by part 5 and the editor.
#pragma once
#include "machine.h"
#include <functional>
#include <string>
#include <vector>

class Runner {
public:
    Runner(std::string name, bool editable);

    void load(const std::vector<int>& program);
    void action(const std::string& what, int n);
    void setEditable(bool yes);
    void setStatus(const std::string& text);  // small text by the buttons
    void askToRun(bool yes);  // outline around Run
    void draw();

    State state;
    std::vector<int> program;
    std::string rolled;  // message from the last time x went round

    bool jumpKnown = true;  // if false, JUMP is shown as "?"
    bool showHex = false;
    int firstWait = 450;  // ms per row at the start
    bool pointAtDone = false;  // point at the row that just ran, not the next one
    std::string lastLine;  // extra HTML under the program
    std::string status;

    std::function<void()> onRun;  // Run or Step
    std::function<void()> onChange;  // redraw anything else
    std::function<void(int row)> onEdit;
    std::function<void()> onEarly;  // clicked a switch before it's unlocked
    std::function<void()> onStop;  // ran out of rows
    std::function<void()> onForever;  // never going to stop

private:
    std::string name;
    bool editable;
    std::vector<int> output;
    int ticks = 0;
    int doneRow = 0;  // last row it ran
    bool drewNow = false;  // that row drew a bar
    int timer = 0;  // 0 = not running
    double startedAt = 0;  // when Run was pressed
    bool forever = false;
    bool saidForever = false;

    bool finished() const { return state.row >= (int)program.size(); }
    void reset();
    void stop();
    void step();
    void keepGoing();  // runs a row and sets a timer for the next one
    std::string ending() const;
};
