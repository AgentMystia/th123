#pragma once

namespace {

void TestYuyuko() {
    Setup setup(kYuyuko);
    SequenceTrace<Yuyuko> fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4, -4);
    CheckFlight(fighter, 217, 9, 95);
    CheckGroundAttack(fighter);
    fighter.SetAction(308);
    assert(fighter.collision_limit == 4);
    fighter.speed.x = 15;
    fighter.speed.y = -10;
    fighter.SetAction(507);
    assert(fighter.skill_index == 4 && !fighter.gravity.y);
    assert(fighter.speed.x == 3 && fighter.speed.y == -2);

    fighter.skill_levels[7] = 2;
    fighter.SetAction(565);
    assert(fighter.skill_index == 7 && !fighter.count);
    fighter.skill_levels[7] = 3;
    fighter.SetAction(566);
    assert(fighter.sequence == 1 && fighter.duration == 6);
    fighter.count = 0;
    fighter.skill_levels[11] = 4;
    fighter.SetAction(570);
    assert(fighter.count == 2 && fighter.visits[0] == 1 && fighter.visits[1] == 2);
    assert(fighter.sequence == 2 && fighter.duration == 7);
    fighter.SetAction(571);
    assert(fighter.skill_index == 11 && !fighter.sequence);
    fighter.SetAction(545);
    assert(fighter.skill_index == 6);
    fighter.SetAction(547);
    assert(fighter.skill_index == 2 && fighter.collision_limit == 1);

    fighter.speed.x = 8;
    fighter.speed.y = -2;
    fighter.SetAction(Character::kStoryIdle);
    assert(fighter.speed.x == 8 && fighter.speed.y == -2);
    fighter.position.y = 160;
    fighter.SetAction(731);
    assert(fighter.action_values[1] == 160 && !fighter.action_values[2]);
}

} // namespace
