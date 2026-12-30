#include "pattern/compiler.h"

namespace pattern {

bool Compiler::ParseDot() {
    ++current;
    unsigned mask = (program->flags & 0x2000) ? 0 :
                         (program->flags & 0x1000) ? 2 : 1;
    static_cast<Dot*>(Append(kDot, sizeof(Dot)))->mask = static_cast<unsigned char>(mask);
    return true;
}

}
