#pragma once

namespace {

void TestSanae() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckGroundAttack(fighter);

    // Ordinary flight keeps the entry velocity, unlike the alternate launch.
    fighter.speed.x = 9;
    fighter.speed.y = -3;
    fighter.SetAction(Character::kFlight);
    assert(fighter.action_values[0] == 3 && fighter.gravity.y == 0.6f);
    assert(fighter.speed.x == 9 && fighter.speed.y == -3);
    CheckFlight(fighter, 217, 12, 95);

    fighter.assist_active[0] = fighter.assist_active[1] = true;
    fighter.SetAction(400);
    assert(!fighter.assist_active[0] && fighter.assist_active[1]);
    fighter.SetAction(416);
    assert(!fighter.assist_active[1] && fighter.gravity.y == 0.05f);
    fighter.accumulated_damage = 123;
    fighter.SetAction(610);
    assert(!fighter.accumulated_damage && !fighter.action_values[0] && !fighter.action_values[1]);
}

} // namespace
