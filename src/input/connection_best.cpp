#include "input/connection_matcher.h"

namespace pattern {

Matches::Iterator Matches::Begin() {
    return captures.size() > 2 ? captures.begin() + 2 : captures.end();
}

unsigned Matches::Size() const {
    return captures.size() < 2 ? 0 : captures.size() - 2;
}

}
