#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseQuoted() {
    const char* start = ++current;
    const char* end;
    for (;;) {
        while (current != last && SyntaxOf(*current) != kEscape) {
            ++current;
        }
        if (current == last) {
            end = current;
            break;
        }
        if (++current == last) {
            Fail(5, current - first);
            return false;
        }
        if (SyntaxOf(*current) == kEndQuote) {
            ++current;
            end = current - 2;
            break;
        }
    }
    for (; start != end; ++start) {
        AppendLiteral(*start);
    }
    return true;
}

}
