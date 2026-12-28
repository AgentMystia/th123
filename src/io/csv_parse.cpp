#include "io/csv.h"

// Only a line feed commits a row. Quotes preserve CR/LF but do not
// escape commas. A comment skips input until the next unquoted LF.
void Csv::Parse(const char* text) {
    comment = false;
    quoted = false;
    const char* cursor = text;
    rows.clear();
    Row line;
    std::string token;
    while (*cursor) {
        char c = *cursor;
        switch (c) {
        case '#':
            comment = true;
            break;
        case ',':
            if (!comment) {
                line.push_back(token);
                token.clear();
            }
            break;
        case '"':
            quoted = !quoted;
            break;
        case '\r':
            if (quoted && !comment)
                token.push_back(c);
            break;
        case '\n':
            if (quoted) {
                if (!comment)
                    token.push_back(c);
            } else {
                if (!comment) {
                    line.push_back(token);
                    token.clear();
                    rows.push_back(line);
                    line.clear();
                }
                comment = false;
            }
            break;
        default:
            if (!comment)
                token.push_back(c);
            break;
        }
        ++cursor;
    }
}
