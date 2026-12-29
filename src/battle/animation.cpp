#include "battle/attack_object.h"
#include "battle/effect_object.h"

#include <cstring>

AnimationObjectBase::AnimationObjectBase() {
    Reset();
}

AnimationObject::AnimationObject() throw() {
    mask = 0;
    screen_space = false;
    shadow = false;
}

AnimationObject::~AnimationObject() {
    ClearMask();
}

void AnimationObject::ClearMask() {
    if (mask) {
        delete mask;
        mask = 0;
    }
}

bool AnimationObject::Advance() {
    ++sequence_time;
    if (++frame_time >= duration && NextFrame()) {
        return NextSequence();
    }
    return false;
}

void AnimationObject::SetAction(short id) {
    action = id;
    SetSequence();
}

void AnimationObject::SetAction(short id, short index) {
    action = id;
    SetSequence(index);
}

AttackObject::AttackObject() {
    std::memset(snapshot.hit_edges, 0, sizeof(snapshot.hit_edges));
    std::memset(snapshot.hurt_edges, 0, sizeof(snapshot.hurt_edges));
    snapshot.hit_count = 0;
    snapshot.hurt_count = 0;
    snapshot.pushbox = 0;
    snapshot.frame = 0;
    extra_box = 0;
    collision = kNoContact;
    collision_limit = 0;
    hit_stop = 0;
    reflections = 0;
    unknown_1a1 = 0;
    accumulated_damage = 0;
    skill_index = -1;
    unknown_1ac = 1;
    owner = 0;
    controller = 0;
    opponent = 0;
    parent = 0;
}

AttackObject::~AttackObject() throw() {
    if (extra_box) {
        delete extra_box;
    }
    typedef std::list<AttackObject*>::iterator Iterator;
    if (parent) {
        Iterator it = parent->children.begin();
        while (it != parent->children.end()) {
            if (*it == this) {
                parent->children.erase(it);
                break;
            }
            ++it;
        }
    }
    if (!children.empty()) {
        Iterator it = children.begin();
        while (it != children.end()) {
            (*it)->parent = 0;
            ++it;
        }
    }
}

CSelectObject::CSelectObject() {}

InfoEffectObject::InfoEffectObject() {}
