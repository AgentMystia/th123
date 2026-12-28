#pragma once

const int kStepsPerDegree = 10;
const int kQuarterTurn = 90 * kStepsPerDegree;
const int kFullTurn = 360 * kStepsPerDegree;

// Share one turn of cosine samples between the integer and float lookups.
class TrigTable {
public:
    TrigTable();

    static const float& Get(int step) {
        return samples[step];
    }

private:
    static float samples[kFullTurn];
};
