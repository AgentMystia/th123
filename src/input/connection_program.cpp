#include "input/connection_compiled.h"
#include "pattern/compiler.h"

// Retail calls the kernel32 import through a linker thunk.
extern "C" unsigned long __stdcall GetUserDefaultLCID();

namespace pattern {

SharedTraits::SharedTraits(Traits* traits) : object(traits), count(traits) {
    EnableOwner(this, traits, traits);
}

}

using namespace pattern;

Program::regex_data()
    : characters(new Traits(GetUserDefaultLCID())), source(NULL), length(0) {}
