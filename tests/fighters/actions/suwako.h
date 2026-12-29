#pragma once

namespace {

void TestSuwako() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 0, 0);
    CheckGroundAttack(fighter);

    fighter.speed.x = 6;
    fighter.speed.y = -2;
    fighter.SetAction(Character::kFlight);
    assert(fighter.speed.x == 6 && fighter.speed.y == -2);
    CheckFlight(fighter, 217, 11.5f, 95);

    fighter.speed.x = 10;
    fighter.speed.y = -20;
    fighter.SetAction(404);
    assert(fighter.speed.x == 3 && fighter.speed.y == -6);
    fighter.speed.x = 10;
    fighter.speed.y = -20;
    fighter.SetAction(651);
    assert(fighter.speed.x == 2 && fighter.speed.y == -4);
    fighter.SetAction(502);
    assert(fighter.speed.x == 1 && fighter.speed.y == -0.8f);
    assert(fighter.collision == AttackObject::kHitContact);

    fighter.strike_immunity = 0;
    fighter.skill_levels[5] = 2;
    fighter.SetAction(525);
    assert(!fighter.strike_immunity && fighter.collision_limit == 10);
    fighter.skill_levels[5] = 3;
    fighter.SetAction(526);
    assert(fighter.strike_immunity == 2);

    const int limits[] = { 3, 3, 4, 5, 5 };
    for (int level = 0; level <= 4; ++level) {
        fighter.skill_levels[10] = static_cast<char>(level);
        fighter.SetAction(550);
        assert(fighter.collision_limit == limits[level]);
        fighter.SetAction(552);
        assert(fighter.collision_limit == limits[level]);
    }
    MarkCounters(fighter);
    fighter.SetAction(570);
    assert(fighter.skill_index == 11 && !fighter.action_data[0] && !fighter.action_data[1]);
    assert(fighter.action_data[2] == 102 && !fighter.action_data[3]);
    assert(fighter.action_data[4] == 104);

    fighter.speed.x = 25;
    fighter.speed.y = -10;
    fighter.SetAction(657);
    assert(fighter.speed.x == 5 && fighter.speed.y == -2);
    assert(fighter.action_values[0] == 5 && fighter.action_values[1] == -2);
    fighter.accumulated_damage = 120;
    fighter.SetAction(610);
    assert(fighter.accumulated_damage == 120);
    fighter.SetAction(609);
    assert(!fighter.accumulated_damage && fighter.collision == AttackObject::kHitContact);
}

} // namespace
