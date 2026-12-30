// VC8 emits the explicitly instantiated pair destructor in this subsection.
// Keep the two records at 00456a90 separate from the string at 00401e00.
#pragma code_seg(push, ".text$s")
#include <utility>
#pragma code_seg(pop)

#include "pattern/compiler.h"
#include "pattern/owner.h"

template std::pair<const std::string, unsigned int>::~pair();

namespace pattern {

SharedCount::SharedCount(CharacterTables* tables) : block(NULL) {
    try {
        block = new boost::detail::sp_counted_impl_p<CharacterTables>(tables);
    } catch (...) {
        DeleteObject(tables);
        throw;
    }
}

}
