#include "input/opening_script.h"
#include "core/math.h"

float OpeningScript::Ease(int curve, float t) const {
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= 1.0f) {
        return 1.0f;
    }
    switch (curve) {
    case 0: return t;
    case 1: return 1.0f - Cos(static_cast<float>(t * 90.0));
    case 2: return Sin(static_cast<float>(t * 90.0));
    default: return 1.0f;
    }
}

// Finishing a cue also records the starting value for the next one.
void OpeningScript::Apply(unsigned char& current, unsigned char& initial,
                          const OpeningCue& cue, unsigned int time) const {
    if (time >= cue.end || cue.start == cue.end) {
        initial = current = static_cast<unsigned char>(cue.color);
    } else if (time <= cue.start) {
        current = initial;
    } else {
        current = static_cast<unsigned char>(initial + (cue.color - initial)
                  * Ease(cue.easing, static_cast<float>(time - cue.start) / (cue.end - cue.start)));
    }
}

void OpeningScript::Apply(float& current, float& initial, const OpeningCue& cue,
                          unsigned int time) const {
    if (time >= cue.end || cue.start == cue.end) {
        initial = current = cue.value;
    } else if (time <= cue.start) {
        current = initial;
    } else {
        current = initial + (cue.value - initial)
                  * Ease(cue.easing, static_cast<float>(time - cue.start) / (cue.end - cue.start));
    }
}
