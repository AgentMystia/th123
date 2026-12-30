#include "io/csv.h"

#if _MSC_VER == 1400
// The table parser and the font field reader share VC8's checked string
// operations. Keep the separate calls used for map growth and field copies.
template __declspec(noinline) std::string** std::_Allocate(size_t, std::string**);
template __declspec(noinline) void std::_Construct(std::string*, const std::string&);
template __declspec(noinline) void std::string::_Chassign(size_t, size_t, char);
template __declspec(noinline) std::string::const_iterator&
    std::string::const_iterator::operator+=(std::string::difference_type);
template __declspec(noinline) std::string::iterator std::string::end();

template __declspec(noinline) void Csv::Row::insert(
    Csv::Row::iterator, Csv::Row::const_iterator, Csv::Row::const_iterator);
#endif

struct CsvToken : public std::string {
    // This call passes the field in ESI. Give it a local name so it never
    // replaces a __thiscall std::string::clear in a different object.
    void Clear() { erase(begin(), end()); }

    // VC8 expands end() only for the common path. Construct the same checked
    // iterator as xstring, including its owner. Quoted CR and LF use push_back.
    __forceinline void Append(char c) {
#if _MSC_VER == 1400
        insert(iterator(_Myptr() + size(), this), c);
#else
        push_back(c);
#endif
    }
};

// Only a line feed commits a row. Quotes preserve CR/LF but do not
// escape commas. A comment skips input until the next unquoted LF.
void Csv::Parse(const char* text) {
    comment = false;
    quoted = false;
    const char* cursor = text;
    rows.clear();
    Row line;
    CsvToken token;
    while (*cursor) {
        switch (*cursor) {
        case '#':
            comment = true;
            break;
        case ',':
            if (!comment) {
                line.push_back(token);
                token.Clear();
            }
            break;
        case '"':
            quoted = !quoted;
            break;
        case '\r':
            if (quoted && !comment)
                token.push_back(*cursor);
            break;
        case '\n':
            if (quoted) {
                if (!comment)
                    token.push_back(*cursor);
            } else {
                if (!comment) {
                    line.push_back(token);
                    token.Clear();
                    rows.push_back(line);
                    line.clear();
                }
                comment = false;
            }
            break;
        default:
            if (!comment)
                token.Append(*cursor);
            break;
        }
        ++cursor;
    }
}
