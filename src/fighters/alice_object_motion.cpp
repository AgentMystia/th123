#include "fighters/alice.h"
#include "core/math.h"

#include <cmath>

bool AliceObject::UpdateThread(short last_sequence) {
    position.x = fighter->position.x;
    position.y = fighter->position.y + 100;
    if (linked_parent) {
        if (direction == 1) {
            rotation.z = -Atan2(linked_parent->position.y - position.y,
                                linked_parent->position.x - position.x);
        } else {
            rotation.z = Atan2(linked_parent->position.y - position.y,
                               linked_parent->position.x - position.x) + 180;
        }
        action_values[0] = (linked_parent->position.x - position.x) *
                           (linked_parent->position.x - position.x);
        action_values[1] = (linked_parent->position.y - position.y) *
                           (linked_parent->position.y - position.y);
        action_values[2] = std::sqrt(action_values[0] + action_values[1]);
        scale.x = action_values[2] / 256;
        if (linked_parent->sequence != last_sequence) {
            return false;
        }
    }
    --lifetime;
    return true;
}

bool AliceObject::ReturnToOwner() {
    action_values[2] = -Atan2(fighter->position.y + 100 - position.y,
                              fighter->position.x - position.x);
    action_values[0] += 2;
    if (action_values[0] > 20) {
        action_values[0] = 20;
    }
    SetVelocity(action_values[2], action_values[0]);
    if (position.x - fighter->position.x > 0) {
        direction = -1;
    }
    if (position.x - fighter->position.x < 0) {
        direction = 1;
    }
    if (std::fabs(fighter->position.x - position.x) < 20 &&
        std::fabs(fighter->position.y + 100 - position.y) < 20) {
        --lifetime;
        return true;
    }
    return false;
}
