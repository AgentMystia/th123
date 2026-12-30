#include "input/connection_matcher.h"

#include <iterator>

namespace pattern {

static inline unsigned Length(const Expression& expression) {
    return expression.Data() ? expression.Data()->length : 0;
}

void Matcher::SetStepLimit(int) {
    typedef unsigned __int64 Count;
    const Count maximum = ~Count(0);
    const Count overflow = maximum - 2;
    const Count allowance = 100000;
    Count size = std::distance(first, last);
    if (!size) {
        size = 1;
    }
    Count length = Length(expression);
    if (!length) {
        length = 1;
    }
    Count square = length * length;
    if (maximum / size < square) {
        max_steps = overflow;
        return;
    }
    Count bound = square * size;
    if (bound > maximum - allowance) {
        max_steps = overflow;
        return;
    }
    max_steps = bound + allowance;
    if (maximum / size < size) {
        max_steps = overflow;
        return;
    }
    Count text = size * size;
    if (text > maximum - allowance) {
        max_steps = overflow;
        return;
    }
    text += allowance;
    if (text > 100000000) {
        text = 100000000;
    }
    if (text > max_steps) {
        max_steps = text;
    }
}

}
