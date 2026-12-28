#include "core/math.h"
#include "core/trig_table.h"

#include <math.h>
#include <stdlib.h>

static const float kPi = 3.1415926535f;

// Preserve the 64-byte stack alignment of the x87 math helpers.
typedef __declspec(align(64)) float AlignedFloat;

float Abs(float value) {
    const AlignedFloat magnitude = value;
    return fabsf(magnitude);
}

float Sin(float angle) {
    const AlignedFloat degrees = angle;
    return TrigTable::Get(
        static_cast<int>(fabs(degrees * kStepsPerDegree - kQuarterTurn) + 0.5f) % kFullTurn);
}

float Cos(float angle) {
    const AlignedFloat degrees = angle;
    return TrigTable::Get(static_cast<int>(fabs(degrees * kStepsPerDegree) + 0.5f) % kFullTurn);
}

float Tan(float degrees) {
    float cosine = Cos(degrees);
    if (cosine != 0.0f) {
        return Sin(degrees) / cosine;
    }
    return 0.0f;
}

float Sin(int degrees) {
    return TrigTable::Get(abs(degrees * kStepsPerDegree - kQuarterTurn) % kFullTurn);
}

float Cos(int degrees) {
    return TrigTable::Get(abs(degrees * kStepsPerDegree) % kFullTurn);
}

float Tan(int degrees) {
    float cosine = Cos(degrees);
    if (cosine != 0.0f) {
        return Sin(degrees) / cosine;
    }
    return 0.0f;
}

float Atan2(float y, float x) {
    return atan2f(y, x) * 180.0f / kPi;
}

float Square(float value) {
    return value * value;
}

int Square(int value) {
    return value * value;
}
