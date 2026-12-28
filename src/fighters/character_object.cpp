#include "fighters/character_object.h"
#include "fighters/object_trail.h"

#include "battle/character.h"

CharacterObject::CharacterObject() {
    parameters = 0;
    trail = 0;
    ignore_time_stop = 0;
    unknown_362 = 0;
    hp = 0;
    max_hp = 0;
}

CharacterObject::~CharacterObject() {
    if (parameters) {
        delete[] parameters;
        parameters = 0;
    }
    if (trail) {
        delete trail;
        trail = 0;
    }
}

void CharacterObject::Tick() {
    if (controller->time_stop && !ignore_time_stop) {
        return;
    }
    if (hit_stop) {
        --hit_stop;
        return;
    }
    Update();
    if (trail) {
        trail->Advance();
    }
}

void CharacterObject::DrawLayer(char layer) {
    if (layer != this->layer) {
        return;
    }
    // The mask encloses both draws and is removed before the next object.
    if (mask) {
        mask->Begin();
        if (trail) {
            trail->Draw();
        }
        AnimationObject::Render();
        mask->End();
    } else {
        if (trail) {
            trail->Draw();
        }
        AnimationObject::Render();
    }
}

void CharacterObject::ReplaceOpponent(Character* previous, Character* next) {
    if (opponent == previous) {
        opponent = next;
    }
}
