// Start draws a part when the page opens, Action is for its buttons
// and Typing is for its text boxes.
#pragma once
#include <string>

void introStart();
void introAction(const std::string& what, int n);
void introTyping(const std::string& text);

void planetStart();
void planetAction(const std::string& what, int n);

void switchesStart();
void switchesAction(const std::string& what, int n);

void addingStart();
void addingAction(const std::string& what, int n);

void machineStart();
void machineAction(const std::string& what, int n);

void programsStart();
void programsAction(const std::string& what, int n);

void compilerStart();
void compilerAction(const std::string& what, int n);
void compilerTyping(const std::string& text);

void ladderStart();
void ladderAction(const std::string& what, int n);

void editorStart();
void editorAction(const std::string& what, int n);
void editorTyping(const std::string& text);

// goalDone("part-3") turns on light 3.
// goalDone("goal-sum") ticks the box with that id, those are only in the extras.
// false if it was already done
bool goalDone(const std::string& id);
bool lightOn(int part);  // 0 to 7
void drawLights(bool wave);  // in part7_ladder.cpp
