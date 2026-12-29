#pragma once

namespace {

void TestSuika() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 5.5f, -5.5f);
    CheckFlight(fighter, 217, 9, 72);
    CheckGroundAttack(fighter);
    fighter.speed.x = -12;
    fighter.SetAction(309);
    assert(fighter.speed.x == -8);
    fighter.speed.x = 6;
    fighter.SetAction(309);
    assert(fighter.speed.x == 6);
    fighter.speed.x = 12;
    fighter.SetAction(309);
    assert(fighter.speed.x == 8);
    fighter.skill_levels[1] = 1;
    fighter.SetAction(520);
    assert(!fighter.collision_limit);
    fighter.skill_levels[1] = 2;
    fighter.SetAction(521);
    assert(fighter.collision_limit == 1);

    for (int id = 797; id <= 798; ++id) {
        fighter.ResetRound();
        unsigned int seed = 2000 + id;
        SeedRandom(seed);
        fighter.SetAction(static_cast<short>(id));
        assert(fighter.speed.y == 3 && fighter.gravity.y == 0.1f);
        unsigned int next = RandomU32();
        const std::list<CharacterObject*>& objects = fighter.objects->Active();
        assert(objects.size() == 8);
        SeedRandom(seed);
        int angle = -20;
        for (std::list<CharacterObject*>::const_iterator it = objects.begin();
             it != objects.end(); ++it) {
            const CharacterObject& shot = **it;
            assert(shot.action == 999 && shot.layer == 1);
            assert(shot.position.x == fighter.position.x && shot.position.y == 100);
            float offset = static_cast<float>(RandomRange(40));
            float speed = 16.0f + RandomRange(12);
            assert(shot.parameters[0] == angle + offset);
            assert(shot.parameters[1] == speed && shot.parameters[2] == 0);
            angle += 45;
        }
        assert(RandomU32() == next);
    }
}

} // namespace
