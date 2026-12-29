#include "battle/attack_object.h"

void AttackObject::AttachCollision(AttackObject* source) {
    parent = source;
    source->children.push_back(this);
}

void AttackObject::RegisterCollision(int value) {
    if (parent) {
        parent->RegisterCollision(value);
        return;
    }
    collision = value;
    collision_limit = snapshot.collision_limit - 1;
    for (std::list<AttackObject*>::iterator it = children.begin();
         it != children.end(); ++it) {
        (*it)->collision = value;
        (*it)->collision_limit = (*it)->snapshot.collision_limit - 1;
    }
}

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

void AttackObject::Reflect(const AttackObject& source) {
    if (parent) {
        parent->Reflect(source);
        return;
    }
    direction = -direction;
    controller = source.controller;
    opponent = source.opponent;
    ++reflections;
    for (std::list<AttackObject*>::iterator it = children.begin();
         it != children.end(); ++it) {
        (*it)->direction = -(*it)->direction;
        (*it)->controller = source.controller;
        (*it)->opponent = source.opponent;
        ++(*it)->reflections;
    }
}
