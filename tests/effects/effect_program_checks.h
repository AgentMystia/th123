#pragma once

#include "effects/effect_programs.h"

#include <assert.h>
#include <string.h>

static unsigned int EffectWord(const unsigned char* data, unsigned int size, unsigned int offset) {
    unsigned int value;
    assert(offset <= size && size - offset >= sizeof(value));
    memcpy(&value, data + offset, sizeof(value));
    return value;
}

// Check the effect selected by the calling code before the mock device
// consumes it. These effects have no parameter or technique annotations.
static void CheckEffectProgram(const void* source, unsigned int size,
                               unsigned int parameters, unsigned int passes) {
    const unsigned char* data = static_cast<const unsigned char*>(source);
    assert(EffectWord(data, size, 0) == 0xfeff0901);
    const unsigned int body = EffectWord(data, size, 4);
    assert(body % 4 == 0 && body <= size - 8);
    const unsigned int header = body + 8;
    assert(EffectWord(data, size, header) == parameters);
    assert(EffectWord(data, size, header + 4) == 1);
    const unsigned int technique = header + 16 + parameters * 16;
    assert(EffectWord(data, size, technique + 4) == 0);
    assert(EffectWord(data, size, technique + 8) == passes);
}
