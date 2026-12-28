#include "core/random.h"

// MT19937 advances in batches. Refill the tail with values from the new batch.
static const int kStateSize = 624;
static const int kLag = 397;
static unsigned int m_RandomState[kStateSize];
static int m_RandomIndex = kStateSize + 1;

void SeedRandom(unsigned int seed) {
    m_RandomState[0] = seed;
    for (m_RandomIndex = 1; m_RandomIndex < kStateSize; ++m_RandomIndex) {
        m_RandomState[m_RandomIndex] =
            1812433253U * (m_RandomState[m_RandomIndex - 1] ^
                           (m_RandomState[m_RandomIndex - 1] >> 30)) + m_RandomIndex;
    }
}

unsigned int RandomU32() {
    static unsigned int twist[] = {0, 0x9908b0dfU};
    unsigned int value;
    if (m_RandomIndex >= kStateSize) {
        if (m_RandomIndex == kStateSize + 1) {
            SeedRandom(5489);
        }
        int i = 0;
        for (; i < kStateSize - kLag; ++i) {
            value = (m_RandomState[i] & 0x80000000U) | (m_RandomState[i + 1] & 0x7fffffffU);
            m_RandomState[i] = m_RandomState[i + kLag] ^ (value >> 1) ^ twist[value & 1];
        }
        for (; i < kStateSize - 1; ++i) {
            value = (m_RandomState[i] & 0x80000000U) | (m_RandomState[i + 1] & 0x7fffffffU);
            m_RandomState[i] =
                m_RandomState[i + kLag - kStateSize] ^ (value >> 1) ^ twist[value & 1];
        }
        value = (m_RandomState[kStateSize - 1] & 0x80000000U) | (m_RandomState[0] & 0x7fffffffU);
        m_RandomState[kStateSize - 1] =
            m_RandomState[kLag - 1] ^ (value >> 1) ^ twist[value & 1];
        m_RandomIndex = 0;
    }

    value = m_RandomState[m_RandomIndex++];
    value ^= value >> 11;
    value ^= (value << 7) & 0x9d2c5680U;
    value ^= (value << 15) & 0xefc60000U;
    return value ^ (value >> 18);
}

unsigned int RandomRange(unsigned int limit) {
    return RandomU32() / (0xffffffffU / limit);
}
