#pragma once

#include "input/connection_pattern.h"
#include "pattern/program.h"

namespace pattern {

struct CompiledProgram : Program {
    CompiledProgram() {}
    explicit CompiledProgram(const SharedTraits& traits) : Program(traits) {}
    void Parse(const char* first, const char* last, unsigned flags);

    unsigned unknown_15c;
};

void EnableOwner(const void* owner, const void* program, ...) throw();

TH123_SIZE(CompiledProgram, 0x160);

}
