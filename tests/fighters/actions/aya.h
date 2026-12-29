#pragma once

namespace {

void TestAya() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 5.5f, -5.5f);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);

    // This attack advances its animation once even at initial entry.
    fighter.SetAction(408);
    assert(fighter.speed.x == 17 && fighter.sequence_time == 1 && fighter.frame_time == 1);
    fighter.speed.x = 0.25f;
    fighter.InitializeAction();
    assert(!fighter.speed.x && fighter.frame_time == 2);
    fighter.SetAction(418);
    assert(fighter.action_values[0] == 25 && !fighter.gravity.y && !fighter.speed.y);
    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(562);
    assert(fighter.skill_index == 3 && fighter.speed.x == 2 && fighter.speed.y == -1);
    fighter.sounds[14] = 80;
    fighter.SetAction(797);
    assert(played_sound == 80 && fighter.speed.x == 6 && fighter.speed.y == -30);
}

} // namespace
