// Real recordings from sounds/: old keyboard keys, a switch and a marimba.
// Nothing plays until sound is turned on.
#pragma once

bool soundOn();
void setSound(bool on, bool quietly = false);  // quietly = don't play anything yet

void playSwitch(bool on);  // higher for on, lower for off
void playTap();
void playRight();  // step done
void playWrong();  // wrong, or nothing happened
void playMade();  // made something new in part 1
void playPart(int part);  // later parts sound higher
void playBar(int number);  // 0 to 15, higher numbers sound higher
void playCompiler(int ticks);
void playAnswer(int depth);  // part 7, lower each time
void playTower(double wait, double step);  // part 7, the answers lighting up
// The ending: one rising note per layer, then a chord. Times are in seconds.
void playEnding(int layers, double wait, double step, double chordAt);
