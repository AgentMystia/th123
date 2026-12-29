#pragma once

namespace {

void TestSakuya() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -6);
    CheckGroundAttack(fighter);
    CheckFlight(fighter, 217, 10.5f, 75);

    // A horizontal speed above the threshold survives the dash.
    fighter.speed.x = 15;
    fighter.speed.y = 8;
    fighter.SetAction(305);
    assert(fighter.speed.x == 15 && !fighter.speed.y);
    fighter.speed.x = 4;
    fighter.SetAction(305);
    assert(fighter.speed.x == 12.5f && fighter.release_orbit);
    fighter.SetAction(304);
    assert(fighter.collision_limit == 2);
    fighter.SetAction(408);
    assert(fighter.collision_limit == 3 && !fighter.preserve_speed);
    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(308);
    assert(fighter.speed.x == 4 && fighter.speed.y == -2 && !fighter.gravity.y);

    for (int i = 0; i < 4; ++i) {
        fighter.speed.x = 8;
        fighter.speed.y = -12;
        fighter.SetAction(static_cast<short>(500 + i));
        assert(!fighter.skill_index && fighter.collision_limit == 4 + i % 2);
        assert(fighter.speed.x == (i >= 2 ? 2 : 0));
        assert(fighter.speed.y == (i >= 2 ? -3 : 0));
    }
    MarkCounters(fighter);
    fighter.SetAction(615);
    assert(fighter.action_data[2] == 102 && !fighter.action_data[4]);
    assert(fighter.collision == AttackObject::kHitContact);
    fighter.SetAction(797);
    assert(fighter.speed.x == 12 && fighter.gravity.y == 0.5f);
    fighter.SetAction(798);
    assert(!fighter.speed.x && !fighter.gravity.y);
}

} // namespace
