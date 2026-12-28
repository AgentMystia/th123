#include "battle/effect_object.h"
#include "battle/attack_object.h"

#include "battle/frame_style.h"

FrameData::~FrameData() {
    if (style) {
        delete style;
    }
}

CharacterFrameData::~CharacterFrameData() {
    for (unsigned int i = 0; i < hit_edges.size(); ++i) {
        if (hit_edges[i]) {
            delete hit_edges[i];
        }
    }
    if (pushbox) {
        delete pushbox;
    }
    hurtboxes.clear();
    hitboxes.clear();
    hit_edges.clear();
}

CharacterPatternData::~CharacterPatternData() {
    frames.clear();
}

PatternData::~PatternData() {
    frames.clear();
}

void EffectObjectBase::Detach(AnimationObject* object) {
    if (owner == object) {
        owner = 0;
    }
}

void CSelectObject::Update() {
    if (Advance() && action == 1) {
        SetAction(2);
    }
}

void CSelectObject::InitializeAction() {}
