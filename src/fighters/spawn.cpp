#include "battle/character.h"

// Objects spawned by a fighter start without a parent and inherit its controller.
CharacterObject* CharacterEx::Spawn(short action, float x, float y, char direction, char layer,
                                     const float* parameters, int count) {
    return objects->Create(0, this, action, x, y, direction, layer, parameters, count);
}
