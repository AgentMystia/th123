#pragma once

namespace {

void TestChirno() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);
    fighter.SetAction(301);
    assert(fighter.collision_limit == 3);

    const int counts[] = {3, 4, 4, 5, 5};
    for (int level = 0; level < 5; ++level) {
        fighter.skill_levels[0] = static_cast<char>(level);
        fighter.speed.x = 12;
        fighter.SetAction(500);
        assert(fighter.action_data[0] == counts[level] && !fighter.speed.x);
        MarkCounters(fighter);
        fighter.speed.x = 20;
        fighter.speed.y = -40;
        fighter.SetAction(503);
        assert(fighter.action_data[0] == counts[level] && fighter.gravity.y == 0.05f);
        assert(!fighter.action_data[1] && !fighter.action_data[2]);
        assert(!fighter.action_data[3] && fighter.action_data[4] == 104);
        assert(fighter.speed.x == 3 && fighter.speed.y == -6);
    }
    fighter.action_values[0] = 15;
    fighter.SetAction(732);
    assert(fighter.action_values[0] == 15);
    fighter.SetAction(733);
    assert(!fighter.action_values[0]);

    fighter.direction = 1;
    fighter.speed.x = 12;
    fighter.speed.y = -1.5f;
    fighter.input.horizontal = -1;
    fighter.input.vertical = 0;
    fighter.ControlDescent();
    assert(fighter.speed.x == 12 && fighter.speed.y == -1.5f);
    fighter.speed.y = -3;
    fighter.ControlDescent();
    assert(fighter.speed.x == -7 && fighter.speed.y == -1.5f);
    fighter.direction = -1;
    fighter.speed.y = -2;
    fighter.ControlDescent();
    assert(fighter.speed.x == 7);
    fighter.speed.x = 12;
    fighter.speed.y = -2;
    fighter.ControlDescent();
    assert(fighter.speed.x == 12);
    fighter.input.horizontal = 0;
    fighter.speed.x = 20;
    fighter.speed.y = -2;
    fighter.ControlDescent();
    assert(fighter.speed.x == 19);
    fighter.input.vertical = 1;
    fighter.speed.y = 1;
    fighter.ControlDescent();
    assert(fighter.action == 733);
    fighter.speed.y = 0;
    fighter.ControlDescent();
    assert(fighter.action == 11 && fighter.frame == 0);
}

} // namespace
