#include "pattern/compiler.h"

namespace pattern {

std::string __fastcall DefaultCollatingName(const std::string& name);

}

using namespace pattern;

std::string CharacterTables::LookupCollatingName(const char* first, const char* last) const {
    if (!collating_names.empty()) {
        std::map<std::string, std::string>::const_iterator found =
            collating_names.find(std::string(first, last));
        if (found != collating_names.end()) {
            return found->second;
        }
    }
    std::string name(first, last);
    name = DefaultCollatingName(name);
    if (!name.empty()) {
        return std::string(name.begin(), name.end());
    }
    if (last - first == 1) {
        return std::string(1, *first);
    }
    return std::string();
}
