#include "battle/character.h"

void CharacterEx::OverrideCameraX(bool enabled, float x) {
    g_Camera.OverrideX(enabled, x);
}

void CharacterEx::OverrideCameraY(bool enabled, float y) {
    g_Camera.OverrideY(enabled, y);
}

void CharacterEx::OverrideCameraScale(bool enabled, float value) {
    g_Camera.OverrideScale(enabled, value);
}
