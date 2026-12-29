#include "fighters/character_object.h"
#include "fighters/object_trail.h"

namespace {

__forceinline void ReplaceTrail(CharacterObjectExBase& object, short id, short frame,
                                float half_width, int length, int subdivisions, BlendMode mode) {
    if (object.trail) {
        delete object.trail;
    }
    object.trail = new ObjectTrail;
    object.trail->Initialize(&object, &object.patterns->find(id)->second->frames[frame], half_width,
                             length, subdivisions, mode);
}

} // namespace

void CharacterObjectExBase::SetTrail(short id, float half_width, int length, int subdivisions,
                                     BlendMode mode) {
    ReplaceTrail(*this, id, 0, half_width, length, subdivisions, mode);
}

void CharacterObjectExBase::SetTrail(short id, short frame, float half_width, int length,
                                     int subdivisions, BlendMode mode) {
    ReplaceTrail(*this, id, frame, half_width, length, subdivisions, mode);
}

void CharacterObjectExBase::ClearTrail() {
    if (trail) {
        delete trail;
        trail = 0;
    }
}

void CharacterObjectExBase::SetTrailAlpha(unsigned char alpha) {
    if (trail) {
        trail->SetColor((static_cast<unsigned long>(alpha) << 24) | 0x00ffffff);
    }
}
