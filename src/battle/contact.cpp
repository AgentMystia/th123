#include "battle/attack_object.h"

void AttackObject::CopyCollision(const AttackObject& source) {
    int used = source.snapshot.collision_limit - source.collision_limit;
    collision = source.collision;
    hit_stop = source.hit_stop;
    collision_limit = snapshot.collision_limit - used;
    for (std::list<AttackObject*>::iterator it = children.begin();
         it != children.end(); ++it) {
        (*it)->collision = source.collision;
        (*it)->hit_stop = source.hit_stop;
        (*it)->collision_limit = (*it)->snapshot.collision_limit - used;
    }
}
