#pragma once

namespace {

void TestMeirin() {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckGroundAttack(fighter);

    fighter.skill_levels[0] = 2;
    fighter.SetAction(500);
    assert(fighter.skill_index == 0 && !fighter.sequence && fighter.duration == 5);
    fighter.skill_levels[0] = 3;
    fighter.SetAction(501);
    assert(fighter.sequence == 3 && fighter.frame == 0 && fighter.duration == 8);
    fighter.sounds[5] = 36;
    fighter.SetAction(798);
    assert(played_sound == 36 && fighter.speed.x == 15 && fighter.gravity.y == 0.5f);
}

} // namespace
