#pragma once

namespace {

void TestTenshi() {
    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4.5f, -4.5f);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);

    fighter.direction = -1;
    fighter.position.x = 140;
    fighter.position.y = 70;
    fighter.speed.x = 25;
    fighter.speed.y = -20;
    fighter.SetAction(404);
    assert(fighter.speed.x == 5 && fighter.speed.y == -4);
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    assert(objects.size() == 1 && objects.front()->action == 848);
    assert(objects.front()->parameters[2] == 2 && objects.front()->layer == -1);
    fighter.SetAction(540);
    assert(objects.size() == 1);
    fighter.SetAction(542);
    assert(objects.size() == 2 && objects.back()->action == 848);
    assert(objects.back()->parameters[2] == 2 && objects.back()->layer == -1);

    EffectTrace effects;
    g_GroundHeight[140] = 15;
    fighter.rotation.z = 45;
    fighter.SetAction(514);
    assert(!fighter.rotation.z && fighter.position.y == 15);
    assert(fighter.speed.x == -10 && !fighter.speed.y);
    effects.Check(fighter, 2, 140, 15, 1);
    fighter.SetAction(514, 1);
    assert(fighter.speed.x == -10 && fighter.speed.y == 10 && fighter.gravity.y == 0.5f);
    assert(effects.calls == 2 && capture.sound == 1);
    g_GroundHeight[140] = 0;

    const int weather = g_WeatherId;
    g_WeatherId = Character::kNoWeather;
    fighter.SetAction(604);
    assert(!fighter.action_data[1]);
    g_WeatherId = 0;
    fighter.SetAction(604);
    assert(fighter.action_data[1] == 1);
    g_WeatherId = weather;

    Tenshi opponent(&setup);
    Prepare(opponent);
    fighter.opponent = &opponent;
    opponent.position.x = 590;
    fighter.SetAction(720);
    assert(fighter.story_jump_speed.x == 10 && fighter.story_jump_speed.y == 25);
    assert(fighter.story_jump_gravity == 25.0f / 45);
    fighter.opponent = &fighter;
    fighter.SetAction(750);
    assert(objects.size() == 3 && objects.back()->action == 940);
    assert(objects.back()->position.x == 110 && objects.back()->position.y == 135);
}

} // namespace
