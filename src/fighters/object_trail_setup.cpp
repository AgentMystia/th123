#include "fighters/character_object.h"
#include "fighters/object_trail.h"

void CharacterObjectExBase::SetTrail(short id, float half_width, int length, int subdivisions,
                                     BlendMode mode) {
    if (trail) {
        delete trail;
    }
    trail = new ObjectTrail;
    trail->Initialize(this, &patterns->find(id)->second->frames[0], half_width,
                      length, subdivisions, mode);
}
