#pragma once

namespace {

void TestYukari() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 4.5f, -4.5f);
    CheckFlight(fighter, 217, 10, 115);

    fighter.preserve_speed = true;
    fighter.speed.x = 4;
    fighter.SetAction(300);
    assert(fighter.speed.x == 3.5f && fighter.preserve_speed);
    assert(fighter.frame_time == 1 && fighter.collision_limit == 1);
    fighter.speed.x = 0.25f;
    fighter.SetAction(330);
    assert(!fighter.speed.x && !fighter.preserve_speed && fighter.frame_time == 1);

    fighter.skill_levels[1] = 2;
    fighter.SetAction(520);
    assert(fighter.collision_limit == 4);
    fighter.skill_levels[1] = 3;
    fighter.SetAction(520);
    assert(fighter.collision_limit == 5);
    fighter.SetAction(521);
    assert(fighter.collision_limit == 4);
    fighter.SetAction(565);
    assert(fighter.center.y == 135 && fighter.collision_limit == 10);

    EffectTrace effects;
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    fighter.SetAction(89);
    fighter.SetAction(89);
    assert(objects.size() == 1 && objects.front()->action == 999);
    assert(effects.calls == 12);
    fighter.SetAction(797);
    assert(objects.size() == 2 && objects.back()->action == 899);
    assert(objects.back()->position.x == 360 && objects.back()->position.y == 100);
    fighter.SetAction(798);
    assert(objects.size() == 3 && objects.back()->action == 899);
    assert(objects.back()->position.x == 920 && objects.back()->position.y == 100);
    assert(objects.back()->layer == -1 && objects.back()->parameters[2] == 0);
}

} // namespace
