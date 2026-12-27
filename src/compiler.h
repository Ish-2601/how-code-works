// Turns a program into rows of switches, just by comparing letter codes.
#pragma once
#include <string>
#include <vector>

struct Row { int instruction; int line; };  // which line of code made this row

struct Compiled {
    std::vector<Row> rows;
    int errorLine = 0;  // 0 = no mistake
    std::string error;
    std::vector<int> instructions() const;
};

Compiled compile(const std::string& code);

// a line of code in plain words, "?" if it isn't valid, "" if it's empty
std::string explainLine(const std::string& line);
