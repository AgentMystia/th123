#include "pattern/compiler.h"

namespace pattern {

void Compiler::ParseRange(CharacterSet& set) {
    CharacterPair begin = ReadSetCharacter(set);
    if (last == current) {
        Fail(7, current - first);
        return;
    }
    if (SyntaxOf(*current) == kMinus) {
        if (last == ++current) {
            Fail(7, current - first);
            return;
        }
        if (SyntaxOf(*current) != kCloseSet) {
            CharacterPair end = ReadSetCharacter(set);
            set.AddRange(begin, end);
            if (SyntaxOf(*current) == kMinus) {
                if (last == ++current) {
                    Fail(7, current - first);
                    return;
                }
                if (SyntaxOf(*current) == kCloseSet) {
                    --current;
                    return;
                }
                Fail(11, current - first);
            }
            return;
        }
        --current;
    }
    set.Add(begin);
}

}
