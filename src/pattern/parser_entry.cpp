#include "input/connection_compiled.h"
#include "pattern/compiler.h"

using namespace pattern;

void CompiledProgram::Parse(const char* first, const char* last, unsigned flags) {
    Compiler compiler(*this);
    compiler.Parse(first, last, flags);
}
