#include "battle/attack_object.h"
#include "battle/effect_object.h"

namespace {

// The two pattern formats differ in memory but use the same sequence links.
// A wrapped sequence has no predecessor. A looping frame never follows the link.

template <class T>
__forceinline void RestartFrames(T& object) {
    object.frame_count = static_cast<short>(object.pattern->frames.size());
    object.SetFrame(0);
}

template <class T>
__forceinline bool AdvanceSequence(T& object) {
    if (object.pattern->next) {
        ++object.sequence;
        object.sequence_time = 0;
        object.pattern = object.pattern->next;
    }
    RestartFrames(object);

    if (!object.pattern->previous) {
        object.sequence = 0;
        object.sequence_time = 0;
        return true;
    }
    return false;
}

template <class T>
__forceinline void RewindSequence(T& object) {
    if (object.pattern->previous) {
        --object.sequence;
        object.sequence_time = 0;
        object.pattern = object.pattern->previous;
    }
    RestartFrames(object);
}

template <class T>
bool AdvanceFrame(T& object) {
    object.frame = (object.frame + 1) % object.frame_count;
    object.LoadFrame();
    if (object.frame == 0 && !object.pattern->loop) {
        return true;
    }
    return false;
}

template <class T>
void RewindFrame(T& object) {
    object.frame = (object.frame - 1 + object.frame_count) % object.frame_count;
    object.LoadFrame();
}

} // namespace

void EffectObjectBase::LoadFrame() {
    frame_data = &pattern->frames[frame];
    frame_time = 0;
    duration = frame_data->duration;
    ApplyFrame();
}

void EffectObjectBase::SetFrame(short index) {
    frame = index;
    LoadFrame();
}

bool EffectObjectBase::NextFrame() {
    return AdvanceFrame(*this);
}

void EffectObjectBase::PreviousFrame() {
    RewindFrame(*this);
}

bool EffectObjectBase::NextSequence() {
    return AdvanceSequence(*this);
}

void EffectObjectBase::PreviousSequence() {
    RewindSequence(*this);
}

void EffectObjectBase::SetSequence(short index) {
    pattern = patterns->find(action)->second;
    sequence = index;
    sequence_time = 0;
    while (index--) {
        pattern = pattern->next;
    }
    RestartFrames(*this);
}

void EffectObjectBase::SetSequence() {
    sequence = 0;
    sequence_time = 0;
    pattern = patterns->find(action)->second;
    RestartFrames(*this);
}

void AttackObject::SetAction(short id) {
    AnimationObject::SetAction(id);
    InitializeAction();
}

void AttackObject::SetAction(short id, short index) {
    AnimationObject::SetAction(id, index);
    InitializeAction();
}

void AttackObject::LoadFrame() {
    attack_frame = &pattern->frames[frame];
    frame_data = attack_frame;
    frame_time = 0;
    duration = frame_data->duration;
    ApplyFrame();
}

void AttackObject::SetFrame(short index) {
    frame = index;
    LoadFrame();
}

bool AttackObject::NextFrame() {
    return AdvanceFrame(*this);
}

void AttackObject::PreviousFrame() {
    RewindFrame(*this);
}

bool AttackObject::NextSequence() {
    return AdvanceSequence(*this);
}

void AttackObject::PreviousSequence() {
    RewindSequence(*this);
}

void AttackObject::SetSequence(short index) {
    // Clear the timer even before the checked map lookup, as in the attack path.
    sequence_time = 0;
    pattern = patterns->find(action)->second;
    sequence = index;
    sequence_time = 0;
    while (index--) {
        pattern = pattern->next;
    }
    RestartFrames(*this);
}

void AttackObject::SetSequence() {
    sequence_time = 0;
    sequence = 0;
    pattern = patterns->find(action)->second;
    RestartFrames(*this);
}
