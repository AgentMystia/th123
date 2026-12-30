#include "pattern/compiler.h"

using namespace pattern;

std::string Traits::LookupCollatingName(const char* first, const char* last) const {
    return tables->LookupCollatingName(first, last);
}
