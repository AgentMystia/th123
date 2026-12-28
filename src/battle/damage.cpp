#include "battle/character.h"

namespace {

__forceinline void ApplyLevel(const AttackObject& obj, float& scale) {
    if (obj.skill_index >= 0 && obj.skill_index < Character::kSkillCount) {
        scale *= obj.owner->skill_levels[obj.skill_index] / 10.0f + 1.0f;
    }
}

__forceinline void ApplyHealthScale(const AttackObject& object, float& scale) {
    if (object.opponent->hp < 0) {
        scale *= 0.7f;
    } else if (object.opponent->max_hp > object.opponent->hp) {
        scale *= static_cast<float>(object.opponent->hp) / object.opponent->max_hp * 0.3f + 0.7f;
    }
}

__forceinline void ApplyCombo(unsigned char flags, float& scale) {
    // The first three reductions can each apply on the same hit.
    if (flags & 1) {
        scale *= 0.8f;
    }
    if (flags & 2) {
        scale *= 0.8f;
    }
    if (flags & 4) {
        scale *= 0.8f;
    }
    if (flags & 8) {
        scale *= 0.85f;
    }
    if (flags & 16) {
        scale *= 0.925f;
    }
}

} // namespace

float AttackObject::DamageScale() {
    float scale = owner->attack_scale * opponent->defense_scale;
    scale *= controller->combo_rate;
    ApplyLevel(*this, scale);
    if (attack_frame->attack_flags & CharacterFrameData::kSpell) {
        scale *= owner->spell_scale;
    }
    if (attack_frame->attack_flags & CharacterFrameData::kSkill) {
        scale *= owner->skill_scale;
    }
    ApplyCombo(controller->combo_flags, scale);
    // The game checks the spell flag again. Both branches use the same health curve.
    if (attack_frame->attack_flags & CharacterFrameData::kSpell) {
        ApplyHealthScale(*this, scale);
    } else {
        ApplyHealthScale(*this, scale);
    }
    return scale;
}

float AttackObject::SnapshotDamageScale() {
    float scale = owner->attack_scale * opponent->defense_scale;
    scale *= controller->combo_rate;
    if (opponent->snapshot.hp < 0) {
        scale *= 0.7f;
    } else if (opponent->max_hp > opponent->snapshot.hp) {
        scale *= static_cast<float>(opponent->snapshot.hp) / opponent->max_hp * 0.3f + 0.7f;
    }
    ApplyLevel(*this, scale);
    if (snapshot.frame->attack_flags & CharacterFrameData::kSpell) {
        scale *= owner->spell_scale;
    }
    if (snapshot.frame->attack_flags & CharacterFrameData::kSkill) {
        scale *= owner->skill_scale;
    }
    ApplyCombo(controller->combo_flags, scale);
    return scale;
}

short AttackObject::Damage() {
    return static_cast<short>(SnapshotDamageScale() * snapshot.frame->damage);
}

short AttackObject::ChipDamage() {
    return static_cast<short>(SnapshotDamageScale() * snapshot.frame->chip_damage);
}
