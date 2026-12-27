#include "compiler.h"
#include "machine.h"

std::vector<int> Compiled::instructions() const {
    std::vector<int> list;
    for (const Row& row : rows) list.push_back(row.instruction);
    return list;
}

// two letters are the same if subtracting their numbers leaves 0
static bool sameLetter(char a, char b) { return a - b == 0; }

static bool startsWith(const std::string& text, const std::string& phrase) {
    if (text.size() < phrase.size()) return false;
    for (size_t i = 0; i < phrase.size(); i++)
        if (!sameLetter(text[i], phrase[i])) return false;
    return true;
}

static bool isExactly(const std::string& text, const std::string& phrase) {
    return text.size() == phrase.size() && startsWith(text, phrase);
}

// Reads the number at the end of a phrase. '0' is letter 48, so take away 48.
// -1 if it isn't a number, 16 if it's too big.
static int readNumber(const std::string& text, size_t from) {
    if (from >= text.size()) return -1;
    int number = 0;
    for (size_t i = from; i < text.size(); i++) {
        int digit = text[i] - 48;
        if (digit < 0 || digit > 9) return -1;
        number = number * 10 + digit;
        if (number > 15) number = 16;
    }
    return number;
}

static bool isWord(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

// Throws away spaces, semicolons and comments. A space between two letters
// or digits stays, because "1 2" isn't 12.
static std::string squash(std::string line) {
    size_t comment = line.find("//");
    if (comment != std::string::npos) line.erase(comment);
    std::string out;
    bool space = false;
    for (char c : line) {
        if (c == ' ' || c == '\t' || c == '\r' || c == ';') {
            space = true;
            continue;
        }
        if (space && !out.empty() && isWord(out.back()) && isWord(c)) out += ' ';
        space = false;
        out += c;
    }
    return out;
}

static Compiled mistake(int line, const std::string& message) {
    Compiled result;
    result.errorLine = line;
    result.error = message + (message.back() == '?' ? "" : ".");
    return result;
}

// phrases that end in a number, and their switches
struct Phrase { std::string text; int switches; };
static const std::vector<Phrase> PHRASES = {
    {"x=x+", KEEP}, {"x+=", KEEP}, {"x=x-", KEEP | FLIP}, {"x-=", KEEP | FLIP},
    {"int x=", 0},   {"x=", 0},
};

// error messages, with special ones for common guesses
static std::string noMatch(const std::string& line) {
    if (startsWith(line, "}while") || startsWith(line, "while"))
        return "JUMP can only check if x is 0, so a loop starts with do { and ends with } while (x != 0)";
    if (startsWith(line, "show(")) return "this machine only remembers x, so the only thing it can show is show(x)";
    return "I don't know this line. Is a word spelled wrong?";
}

Compiled compile(const std::string& code) {
    Compiled result;
    struct Loop { int row, line; };
    std::vector<Loop> openLoops;

    size_t start = 0;
    for (int lineNumber = 1; start <= code.size(); lineNumber++) {
        size_t end = code.find('\n', start);
        if (end == std::string::npos) end = code.size();
        const std::string original = code.substr(start, end - start);
        const std::string line = squash(original);
        start = end + 1;
        if (line.empty()) continue;

        // "do {" doesn't make a row, just remember where it is
        if (isExactly(line, "do{")) {
            openLoops.push_back({(int)result.rows.size(), lineNumber});
            continue;
        }

        int instruction = -1;
        if (isExactly(line, "}while(x!=0)")) {
            if (openLoops.empty()) return mistake(lineNumber, "this loop ends, but it never started with do {");
            instruction = JUMP | openLoops.back().row;
            openLoops.pop_back();
        } else if (isExactly(line, "show(x)")) {
            instruction = SHOW | KEEP;
        } else {
            for (const Phrase& phrase : PHRASES) {
                if (!startsWith(line, phrase.text)) continue;
                int number = readNumber(line, phrase.text.size());
                if (number < 0) continue;
                if (number > 15) return mistake(lineNumber, "that number is too big. Four switches only go up to 15");
                instruction = phrase.switches | number;
                break;
            }
        }

        if (instruction < 0) return mistake(lineNumber, noMatch(line));
        result.rows.push_back({instruction, lineNumber});
        if (result.rows.size() > 16) return mistake(lineNumber, "that's too long. The machine only has 16 rows");
    }

    if (!openLoops.empty()) return mistake(openLoops.back().line, "this loop starts but never ends with } while (x != 0)");
    if (result.rows.empty()) return mistake(1, "there's nothing here to compile yet");
    return result;
}

std::string explainLine(const std::string& original) {
    const std::string line = squash(original);
    if (line.empty()) return original.find("//") == std::string::npos ? "" : "a note for people";
    if (isExactly(line, "do{")) return "the loop starts here";
    if (isExactly(line, "}while(x!=0)")) return "if x isn't 0, loop again";
    if (isExactly(line, "show(x)")) return "draw x on the screen";
    for (const Phrase& phrase : PHRASES) {
        if (!startsWith(line, phrase.text)) continue;
        int number = readNumber(line, phrase.text.size());
        if (number < 0) continue;
        if (number > 15) return "?";
        std::string n = std::to_string(number);
        if (phrase.switches & FLIP) return "take " + n + " away from x";
        return phrase.switches ? "add " + n + " to x" : "put " + n + " in x";
    }
    return "?";
}
