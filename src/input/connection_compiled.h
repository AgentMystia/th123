#pragma once

#include "input/connection_pattern.h"
#include "pattern/program.h"

namespace boost {
namespace re_detail {

template <>
class basic_regex_implementation<char, pattern::NativeTraits> : public pattern::Program {
public:
    basic_regex_implementation() {}
    explicit basic_regex_implementation(const pattern::SharedTraits& traits)
        : pattern::Program(traits) {}
    void Parse(const char* first, const char* last, unsigned flags);
};

}
}

namespace pattern {

void EnableOwner(const void* owner, const void* program, ...) throw();

TH123_SIZE(CompiledProgram, 0x160);

}
