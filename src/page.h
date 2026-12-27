// C++ can't touch the page itself, so page.cpp wraps the bits of JavaScript we need.
#pragma once
#include <string>

void setHtml(const std::string& id, const std::string& html);
void setText(const std::string& id, const std::string& text);
void setClass(const std::string& id, const std::string& name, bool on);
void setValue(const std::string& id, const std::string& value);
void setRows(const std::string& id, int rows);  // height of a text box, in lines
void setHidden(const std::string& id, bool hidden);
void setDisabled(const std::string& id, bool disabled);
void setPressed(const std::string& id, bool pressed);  // for buttons that stay on or off
void setLabel(const std::string& id, const std::string& label);  // for screen readers
void announce(const std::string& text);  // screen readers only
void catchFocus(const std::string& id);  // where the keyboard goes if the button you pressed is gone
void moveFocus(const std::string& id);
void showAll(const std::string& id);  // scrolls just enough to fit it in the window
void showAbove(const std::string& id);  // on narrow screens, scrolls up if its top is cut off
bool lessMotion();  // from the computer's settings or the button
void setLessMotion(bool yes);  // nothing moves until this is called
bool computerWantsLessMotion();
void startListening();  // clicks and typing go to main.cpp

// Saved in localStorage. If that's blocked, nothing breaks.
void remember(const std::string& name, const std::string& value);
std::string recall(const std::string& name);  // "" if it isn't there
void startAgain();  // clears everything except Less motion, then reloads
void keepPlace();  // keeps your place after a reload, call it once the page is drawn

std::string escapeHtml(const std::string& text);
