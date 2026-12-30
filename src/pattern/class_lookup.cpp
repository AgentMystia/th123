#include "pattern/compiler.h"

namespace pattern {

int ClassIndex(const char* first, const char* last);

// Entry zero handles an unrecognized name. The remaining entries follow class_names.
extern const unsigned class_masks[] = {
    0, 0x104, 0x100, 0x40, 0x20, 4, 4, 0x597, 0x1000, 2, 2,
    0x5df, 0x10, 8, 8, 1, 0x800, 1, 0x2000, 0x504, 0x504, 0x80
};

}

using namespace pattern;

unsigned CharacterTables::LookupClassExact(const char* first, const char* last) const {
    if (!aliases.empty()) {
        std::map<std::string, unsigned>::const_iterator found =
            aliases.find(std::string(first, last));
        if (found != aliases.end()) {
            return found->second;
        }
    }
    unsigned index = ClassIndex(first, last) + 1;
    return index < sizeof(class_masks) / sizeof(unsigned) ? class_masks[index] : 0;
}

unsigned CharacterTables::LookupClass(const char* first, const char* last) const {
    unsigned mask = LookupClassExact(first, last);
    if (mask) {
        return mask;
    }
    // The parser supplies a nonempty class name.
    std::string name(first, last);
    for (unsigned i = 0; i < name.size(); ++i) {
        const char folded = lower[static_cast<unsigned char>(name[i])];
        name[i] = folded;
    }
    return LookupClassExact(&*name.begin(), &*name.begin() + name.size());
}
