#pragma once

#include "fighters/object_manager.h"
#include "battle/object_manager_impl.h"

#include <cstring>

template <class Fighter, class Object>
CharacterObjectEx<Fighter, Object>::~CharacterObjectEx() {
    // A child may expire before or after its parent. Unlink in both directions.
    typedef typename std::list<Object*>::iterator Iterator;
    if (linked_parent) {
        Iterator it = linked_parent->linked_children.begin();
        while (it != linked_parent->linked_children.end()) {
            if (*it == this) {
                linked_parent->linked_children.erase(it);
                break;
            }
            ++it;
        }
    }
    if (!linked_children.empty()) {
        Iterator it = linked_children.begin();
        while (it != linked_children.end()) {
            (*it)->linked_parent = 0;
            ++it;
        }
    }
}

template <class Fighter, class Object>
void CharacterObjectEx<Fighter, Object>::Attach(Object* parent) {
    if (parent) {
        linked_parent = parent;
        source_object = parent;
        parent->linked_children.push_back(static_cast<Object*>(this));
    }
}

template <class Fighter, class Object>
CharacterObject* CharacterObjectEx<Fighter, Object>::Spawn(
    short action, float x, float y, char direction, char layer, const float* parameters, int count) {
    return fighter->objects->Create(0, controller, action, x, y, direction, layer, parameters, count);
}

template <class Fighter, class Object>
CharacterObject* CharacterObjectEx<Fighter, Object>::SpawnChild(
    short action, float x, float y, char direction, char layer, const float* parameters, int count) {
    return fighter->objects->Create(this, controller, action, x, y, direction, layer, parameters, count);
}

template <class Fighter, class Object>
CharacterObjectManager<Fighter, Object>::CharacterObjectManager(Fighter* owner) : owner(owner) {
    // Reserve all initial slots before the first battle frame.
    this->Reserve(256);
}

template <class Fighter, class Object>
CharacterObject* CharacterObjectManager<Fighter, Object>::Create(
    CharacterObject* parent, Character* controller, short action, float x, float y,
    char direction, char layer, const float* parameters, int count) {
    Object* object = static_cast<Object*>(this->Acquire());
    // A reflected object borrows assets from its original owner.
    Fighter* fighter = owner;
    object->fighter = fighter;
    object->source = fighter;
    object->owner = fighter;
    object->textures = fighter->textures;
    object->patterns = fighter->patterns;
    if (parent) {
        object->Attach(static_cast<Object*>(parent));
    }
    // A null source with a positive count reserves space for an action to fill.
    if (count > 0) {
        object->parameters = new float[count];
        if (parameters) {
            std::memcpy(object->parameters, parameters, count * sizeof(float));
        }
    }
    object->controller = controller;
    object->opponent = controller->opponent;
    object->position.x = x;
    object->position.y = y;
    object->direction = direction;
    object->layer = layer;
    object->SetAction(action);
    return object;
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::ClearObjects() {
    this->ReleaseAll();
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::BeginFrame() {
    this->Visit(&CharacterObject::UpdateState);
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::Update() {
    // The whole pool pauses for the opponent. Tick checks the individual
    // controller separately because ownership may have changed.
    if (!owner->opponent->time_stop) {
        this->ForEach(&CharacterObject::Tick);
    }
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::Draw(char layer) {
    this->ForEach(&CharacterObject::DrawLayer, layer);
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::DrawShadows() {
    this->Visit(&CharacterObject::RenderShadow);
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::DrawCollision() {
    this->Visit(&CharacterObject::DrawCollision);
}

template <class Fighter, class Object>
void CharacterObjectManager<Fighter, Object>::ReplaceOpponent(Character* previous, Character* next) {
    this->Visit(&CharacterObject::ReplaceOpponent, previous, next);
}

template <class Fighter, class Object>
std::list<CharacterObject*>& CharacterObjectManager<Fighter, Object>::Active() {
    return this->active;
}
