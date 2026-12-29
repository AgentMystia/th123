#pragma once

namespace {

void TestMarisa() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckGroundAttack(fighter);

    fighter.unknown_890[0] = fighter.unknown_890[2] = 9;
    MarkCounters(fighter);
    fighter.SetAction(420);
    assert(!fighter.unknown_890[0] && !fighter.unknown_890[2]);
    assert(fighter.action_data[2] == 102 && fighter.action_data[4] == 104);
    fighter.SetAction(430);
    assert(fighter.action_data[2] == 102 && !fighter.action_data[4]);

    fighter.skill_levels[0] = 0;
    fighter.SetAction(504);
    assert(fighter.speed.x == 10 && fighter.speed.y == 10 && fighter.gravity.y == 0.55f);
    assert(fighter.collision == AttackObject::kNoContact);
    fighter.skill_levels[0] = 1;
    fighter.SetAction(504);
    assert(fighter.collision == AttackObject::kHitContact);

    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(542);
    assert(fighter.speed.x == 2 && fighter.speed.y == -1 && fighter.gravity.y == 0.025f);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject* shot = fighter.objects->Active().front();
    assert(shot->action == 820 && shot->layer == -1 && shot->parameters[2] == 11);
    fighter.SetAction(603);
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject* spell = fighter.objects->Active().back();
    assert(spell->action == 853 && spell->layer == -1 && spell->parameters[2] == 10);
    assert(shot->parameters[2] == 11);

    fighter.unknown_890[1] = 0;
    fighter.SetAction(615);
    assert(!fighter.sequence && fighter.duration == 5);
    fighter.unknown_890[1] = 1;
    fighter.SetAction(615);
    assert(fighter.sequence == 1 && fighter.duration == 6);
}

} // namespace
