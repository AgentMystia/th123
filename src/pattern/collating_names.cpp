#include "pattern/compiler.h"

// The digraph path calls the shared string constructor at 00401dc0.
template __declspec(noinline) std::basic_string<char>::basic_string(const char*);

namespace pattern {

// The index of an ASCII name is the value of the corresponding character.
__declspec(selectany) const char* ascii_names[] = {
    "NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "alert", "backspace", "tab", "newline",
    "vertical-tab", "form-feed", "carriage-return", "SO", "SI", "DLE", "DC1", "DC2", "DC3",
    "DC4", "NAK", "SYN", "ETB", "CAN", "EM", "SUB", "ESC", "IS4", "IS3", "IS2", "IS1",
    "space", "exclamation-mark", "quotation-mark", "number-sign", "dollar-sign",
    "percent-sign", "ampersand", "apostrophe", "left-parenthesis", "right-parenthesis",
    "asterisk", "plus-sign", "comma", "hyphen", "period", "slash", "zero", "one", "two",
    "three", "four", "five", "six", "seven", "eight", "nine", "colon", "semicolon",
    "less-than-sign", "equals-sign", "greater-than-sign", "question-mark", "commercial-at",
    "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R",
    "S", "T", "U", "V", "W", "X", "Y", "Z", "left-square-bracket", "backslash",
    "right-square-bracket", "circumflex", "underscore", "grave-accent", "a", "b", "c", "d",
    "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t", "u", "v",
    "w", "x", "y", "z", "left-curly-bracket", "vertical-line", "right-curly-bracket",
    "tilde", "DEL", ""
};

__declspec(selectany) const char* digraph_names[] = {
    "ae", "Ae", "AE", "ch", "Ch", "CH", "ll", "Ll", "LL", "ss", "Ss", "SS", "nj", "Nj", "NJ",
    "dz", "Dz", "DZ", "lj", "Lj", "LJ", ""
};

std::string __fastcall DefaultCollatingName(const std::string& name) {
    unsigned i;
    for (i = 0; *ascii_names[i]; ++i) {
        if (name == ascii_names[i]) {
            return std::string(1, static_cast<char>(i));
        }
    }
    for (i = 0; *digraph_names[i]; ++i) {
        if (name == digraph_names[i]) {
            return digraph_names[i];
        }
    }
    return std::string();
}

}
