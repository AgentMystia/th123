#pragma once

namespace {

void TestUdonge() {
    Setup setup(kUdonge);
    Udonge fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4, -4);
    CheckGroundAttack(fighter);
    CheckFlight(fighter, 217, 11, 95);
    fighter.rotation.z = 10;
    fighter.SetAction(Character::kFlight);
    assert(fighter.action_values[0] == 9 && fighter.rotation.z == 10);

    const int speeds[] = {
        -15, -20, -25, -25, 0, -20, -10, -15, -20,
        -25, 0, -20, -10, -15, -20, -25, 0, -20
    };
    for (int i = 0; i < 18; ++i) {
        fighter.opacity = 0;
        fighter.opacity_scale = 0.5f;
        fighter.channels.alpha = 20;
        fighter.knockback.x = 9;
        fighter.knockback.y = 5;
        fighter.SetAction(static_cast<short>(50 + i));
        assert(fighter.opacity == 255 && fighter.opacity_scale == 1);
        assert(fighter.channels.alpha == 255 && !fighter.rotation.z);
        assert(!fighter.knockback.x && !fighter.knockback.y);
        assert(fighter.speed.x == speeds[i] && !fighter.speed.y);
    }
    fighter.speed.x = 12;
    fighter.speed.y = -8;
    fighter.SetAction(308);
    assert(!fighter.opacity && fighter.speed.y == 5.5f && fighter.gravity.y == 0.5f);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& image = *fighter.objects->Active().front();
    assert(image.action == 848 && image.parameters[2] == 5);
    assert(image.parameters[0] == 12 && image.parameters[1] == -8);
    fighter.SetAction(99);
    assert(!fighter.opacity);
    fighter.SetAction(98);
    assert(fighter.opacity == 255);

    fighter.skill_levels[10] = 3;
    fighter.SetAction(550);
    assert(!fighter.action_data[3]);
    fighter.skill_levels[10] = 4;
    fighter.SetAction(551);
    assert(fighter.graze_time == 2 && fighter.action_data[3] == 1);
}

} // namespace
