#include "pattern/compiler.h"

#include <string.h>

namespace pattern {

void Compiler::FillMap(unsigned char* map, unsigned char mask) const {
    if (map) {
        if (!*map) {
            memset(map, mask, 256);
        } else {
            for (unsigned i = 0; i < 256; ++i) {
                map[i] |= mask;
            }
        }
        *map |= 4;
    }
}

bool Compiler::Seen(const State* state) const {
    if (state->type == kLoop || (state->type > kRestart && state->type <= kRepeatLongSet)) {
        unsigned id = static_cast<const Loop*>(state)->id;
        if (id > 64) {
            return true;
        }
        if (visited & (1ui64 << id)) {
            return true;
        }
    }
    return false;
}

void Compiler::Visit(const State* state) {
    if (state->type == kLoop || (static_cast<unsigned>(state->type - kRepeatDot) <= 3)) {
        unsigned id = static_cast<const Loop*>(state)->id;
        if (id <= 64) {
            visited |= 1ui64 << id;
        }
    }
}

}
