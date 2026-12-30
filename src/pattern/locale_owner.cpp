#include "pattern/compiler.h"
#include "pattern/owner.h"

namespace pattern {

SharedCount::SharedCount(CharacterTables* tables) : block(NULL) {
    try {
        block = new Owner<CharacterTables>(tables);
    } catch (...) {
        DeleteObject(tables);
        throw;
    }
}

}
