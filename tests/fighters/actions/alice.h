#pragma once

namespace {

void TestAlice() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -6);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckGroundAttack(fighter);

    MarkCounters(fighter);
    fighter.speed.x = 12;
    fighter.speed.y = -6;
    fighter.SetAction(507);
    assert(fighter.speed.x == 3 && fighter.speed.y == -1.5f && !fighter.gravity.y);
    assert(fighter.collision == AttackObject::kHitContact);
    assert(!fighter.action_data[0] && !fighter.action_data[1]);
    assert(fighter.action_data[2] == 102 && !fighter.action_data[3] && !fighter.action_data[4]);

    fighter.SetAction(408);
    assert(fighter.speed.x == 7.5f);
    fighter.speed.x = 11;
    fighter.SetAction(418);
    assert(fighter.speed.x == 11);
    fighter.SetAction(565);
    assert(fighter.release_doll && !fighter.speed.x);
    fighter.SetAction(567);
    assert(!fighter.release_doll);

    int before = capture.sound_count;
    fighter.SetAction(798);
    assert(capture.sound_count == before + 1 && capture.sound == 31);
    assert(fighter.speed.x == 12 && !fighter.speed.y && fighter.gravity.y == 0.5f);
}

} // namespace
