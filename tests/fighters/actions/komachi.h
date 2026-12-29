#pragma once

namespace {

void TestKomachi() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);

    MarkCounters(fighter);
    fighter.SetAction(415);
    assert(!fighter.action_data[3] && fighter.action_data[4] == 104);
    fighter.SetAction(414);
    assert(!fighter.action_data[4] && fighter.action_data[2] == 102);
    fighter.SetAction(525);
    assert(fighter.skill_index == 5 && fighter.collision_limit == 8);
    fighter.SetAction(526);
    assert(fighter.skill_index == 5 && fighter.collision_limit == 12);
    fighter.SetAction(551);
    assert(fighter.skill_index == 10 && fighter.action_values[0] == 1);
    fighter.SetAction(550);
    assert(fighter.skill_index == 10 && fighter.action_values[0] == 0);
}

} // namespace
