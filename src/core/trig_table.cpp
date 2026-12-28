#include "core/trig_table.h"
#include "core/random.h"

#include <math.h>

static TrigTable m_TrigTable;
float TrigTable::samples[kFullTurn];

TrigTable::TrigTable() {
    for (int i = 0; i < kFullTurn; ++i) {
        samples[i] = static_cast<float>(
            cos(i / static_cast<double>(kStepsPerDegree) * 3.1415926535 / 180.0));
    }

    // The tangent lookup tests for an exact zero at the poles.
    samples[0] = 1.0f;
    samples[kQuarterTurn] = 0.0f;
    samples[2 * kQuarterTurn] = -1.0f;
    samples[3 * kQuarterTurn] = 0.0f;
    SeedRandom(0);
}
