#include "pattern/compiler.h"

using namespace pattern;

std::string Traits::Transform(const char* first, const char* last) const {
    return MakeSortKey(tables->locale, first, last);
}

std::string Traits::TransformPrimary(const char* first, const char* last) const {
    return tables->Primary(first, last);
}

std::string CharacterTables::Transform(const char* first, const char* last) const {
    return MakeSortKey(locale, first, last);
}
