#pragma once

namespace {

void TestRemilia() {
    Setup setup(kRemilia);
    SequenceTrace<Remilia> fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6.5f, -6.5f);
    CheckGroundAttack(fighter);
    CheckFlight(fighter, 217, 17.5f, 95);
    fighter.rotation.z = 10;
    fighter.SetAction(Character::kFlight);
    assert(fighter.rotation.z == 10 && fighter.center.y == 75);
    assert(fighter.action_values[0] == 25);
    fighter.SetAction(321);
    assert(fighter.collision_limit == 2);

    fighter.skill_levels[8] = 1;
    fighter.SetAction(510);
    assert(fighter.skill_index == 8 && !fighter.count);
    fighter.skill_levels[8] = 2;
    fighter.SetAction(511);
    assert(fighter.count == 1 && fighter.visits[0] == 3 && fighter.duration == 8);
    fighter.count = 0;
    fighter.skill_levels[8] = 4;
    fighter.SetAction(510);
    assert(fighter.count == 2 && fighter.visits[0] == 3 && fighter.visits[1] == 4);
    assert(fighter.sequence == 4 && fighter.duration == 9);

    fighter.SetAction(600);
    assert(fighter.action_values[0] == 240);
    fighter.SetAction(603);
    assert(fighter.action_values[0] == 320);
    fighter.SetAction(602);
    assert(fighter.collision_limit == 20);
}

} // namespace
