#pragma once

namespace {

void TestJumpSetup() {
    Fighter player;
    player.direction = -1;
    player.preserve_speed = 0;
    player.input.vertical = -1;
    player.input.horizontal = -1;
    player.input.buttons[3] = 1;
    player.action = Character::kJumpForward;
    player.InitializeCommonAction();
    assert(player.action == Character::kJumpCancelForward);
    player.action = Character::kJumpBack;
    player.speed.x = 3;
    player.gravity.y = 5;
    player.InitializeCommonAction();
    assert(player.action == Character::kJumpBack && !player.speed.x && !player.gravity.y);

    // A latched command can upgrade a jump even after the buttons are released.
    player.input.buttons[3] = 0;
    player.movement_commands = Character::kHighJumpBack;
    player.InitializeCommonAction();
    assert(player.action == Character::kJumpCancelBack);
    player.preserve_speed = 1;
    player.speed.x = 4;
    player.gravity.y = 3;
    player.InitializeCommonAction();
    assert(player.speed.x == 4 && player.gravity.y == 0);

    player.action = Character::kLand;
    player.InitializeCommonAction();
    assert(!player.speed.x && capture.sound == 30);
}

void TestKnockbackSetup() {
    Fighter player;
    player.knockback.x = 6;
    player.knockback.y = -3;
    player.clamp_horizontal = player.clamp_vertical = false;
    player.rotation.z = 180;
    player.action = 70;
    player.InitializeCommonAction();
    assert(player.speed.x == -6 && player.speed.y == -3 && player.gravity.y == 0.8f);
    assert(player.clamp_horizontal && player.clamp_vertical && !player.rotation.z);
    assert(player.action_data[0] == -1);
    player.knockback.x = -4;
    player.InitializeCommonAction();
    assert(player.speed.x == 4 && player.action_data[0] == 1);
    player.action = 71;
    player.InitializeCommonAction();
    assert(player.action_data[0] == 7 && player.gravity.y == 0.5f);
    player.action = 73;
    player.InitializeCommonAction();
    assert(player.action_data[0] == 7 && player.gravity.y == 0.8f);
    player.action = 53;
    player.action_data[1] = 2;
    player.InitializeCommonAction();
    assert(player.speed.x == -25 && player.speed.y == 0);
    assert(!player.knockback.x && !player.knockback.y);
    assert(!player.action_data[0] && !player.action_data[1]);

    player.collision = 2;
    player.guard_push_used = true;
    player.action = 163;
    player.InitializeCommonAction();
    assert(!player.collision && player.speed.x == -6 && player.guard_push_used);
    player.action = 157;
    player.InitializeCommonAction();
    assert(player.speed.x == -14.5f && !player.guard_push_used);
    player.action = Character::kAirGuardAction;
    player.InitializeCommonAction();
    assert(player.speed.x == -6 && player.speed.y == 12 && player.gravity.y == 0.75f);
}

// Check the free-standing speed bonus object at the actual 46eb30 delegation point.
class BonusObjects : public RoundObjects {
public:
    BonusObjects() : calls(0) {}

    virtual CharacterObject* Create(CharacterObject* parent, Character* owner, short action,
                                    float x, float y, char direction, char layer,
                                    const float* parameters, int count) {
        assert(!parent && owner && action == 1010 && layer == 1);
        assert(x == owner->position.x && y == owner->position.y && direction == owner->direction);
        assert(count == 3 && !parameters[0] && !parameters[1] && parameters[2] == 1);
        ++calls;
        return 0;
    }

    int calls;
};

void TestImpactAndItems() {
    Fighter player;
    PatternData pattern;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    effects.textures.push_back(222);
    pattern.frames.resize(1);
    const int ids[] = { 38, 59, 131, 132, 133, 134, 139, 201 };
    for (int i = 0; i < sizeof(ids) / sizeof(*ids); ++i) {
        effects.patterns[ids[i]] = &pattern;
    }
    player.action = 76;
    player.action_data[0] = 0;
    player.center_x = -5;
    player.center_y = 92;
    player.direction = -1;
    player.position.y = 12;
    g_WeatherId = 1;
    g_Camera.shake_amplitude = 0;
    player.InitializeCommonAction();
    assert(player.hit_stop == 5 && player.action_data[0] == 1);
    assert(player.center.x == -5 && player.center.y == 92);
    assert(effects.active.size() == 7 && g_Camera.shake_amplitude == 2 && capture.sound == 22);
    std::list<EffectObjectBase*>::iterator it = effects.active.begin();
    for (int i = 0; i < 7; ++i, ++it) {
        EffectObjectBase& effect = **it;
        assert(effect.action == (i < 5 ? 201 : i == 5 ? 38 : 59));
        assert(effect.position.x == (i < 5 ? 100 : 150) && effect.position.y == 112);
        assert(effect.owner == &player && effect.direction == -1 && effect.layer == 1);
    }

    BonusObjects* bonuses = new BonusObjects;
    player.objects = bonuses;
    player.action = 691;
    player.action_data[0] = 10;
    player.speed_bonus = 3;
    player.InitializeCommonAction();
    player.InitializeCommonAction();
    assert(bonuses->calls == 2 && player.speed_bonus == 4 && effects.active.back()->action == 134);
    player.action_data[0] = 19;
    player.rainbow_level = 1;
    player.rainbow_time = 0;
    player.InitializeCommonAction();
    assert(effects.active.back()->action == 132 && player.rainbow_time == 0);
    player.InitializeCommonAction();
    player.InitializeCommonAction();
    assert(effects.active.back()->action == 139);
    assert(player.rainbow_level == 3 && player.rainbow_time == 840);
    g_WeatherId = Character::kNoWeather;
    g_EffectManager = 0;
}

} // namespace
