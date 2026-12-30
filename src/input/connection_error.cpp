#include "input/connection_matcher.h"
#include "pattern/compiler.h"

namespace pattern {

void MatchError(const Traits& traits, int code) {
    std::runtime_error error(traits.Message(code));
    RaiseRuntime(error);
}

}
