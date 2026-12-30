namespace pattern {

const char* __fastcall SyntaxLabel(unsigned char syntax) {
    const char* labels[] = {
        "", "(", ")", "$", "^", ".", "*", "+",
        "?", "[", "]", "|", "\\", "#", "-", "{",
        "}", "0123456789", "b", "B", "<", ">", "", "",
        "A`", "z'", "\n", ",", "a", "f", "n", "r",
        "t", "v", "x", "c", ":", "=", "e", "",
        "", "", "", "", "", "", "", "E",
        "Q", "X", "C", "Z", "G", "!", "p", "P",
        "N", "g", "K", "R"
    };
    return syntax < 60 ? labels[syntax] : "";
}

}
