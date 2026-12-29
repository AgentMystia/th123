#pragma once

namespace {

void TestUtsuho() {
    Setup setup(kUtsuho);
    Utsuho fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckGroundAttack(fighter);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckFlight(fighter, 216, 14, 95);
    CheckFlight(fighter, 217, 13.5f, 95);
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    assert(objects.size() == 1 && objects.front()->action == 990);

    BackgroundManager background;
    g_BackgroundManager = &background;
    fighter.auxiliary_textures.assign(3, 0);
    fighter.auxiliary_textures[2] = 222;
    fighter.clamp_horizontal = false;
    fighter.flag_868 = false;
    fighter.accumulated_damage = 800;
    fighter.hp = 1;
    fighter.SetAction(740);
    assert(fighter.clamp_horizontal && fighter.flag_868);
    assert(fighter.hp == fighter.max_hp && !fighter.accumulated_damage);
    assert(objects.size() == 16 && fighter.background_time == -1);
    std::list<CharacterObject*>::const_iterator it = objects.begin();
    const CharacterObject* left = *++it;
    const CharacterObject* top = *++it;
    assert(left->action == 1201 && left->position.x == 180 && left->position.y == 130);
    assert(left->layer == 2 && left->parameters[2] == 0);
    assert(top->action == 1202 && top->position.x == fighter.position.x);
    assert(top->position.y == 100 && top->layer == -1 && top->parameters[2] == 1);

    const int columns[] = {320, 0, 640, 960};
    for (int i = 0; i < 13; ++i) {
        const CharacterObject& object = **++it;
        assert(object.action == 970 && object.layer == 1 && object.direction == 1);
        float* p = object.parameters;
        assert(p[1] == 1 && p[3] == (i < 12 ? 90 : 120));
        if (i < 4) {
            assert(!object.position.x && object.position.y == (i < 2 ? 64 : 416));
            assert(p[0] == 0 && p[2] == (i % 2 ? 2 : 3));
        } else if (i < 12) {
            assert(object.position.x == columns[(i - 4) / 2]);
            assert(object.position.y == (i % 2 ? 240 : 242));
            assert(p[0] == 240 && p[2] == (i % 2 ? 4 : 5));
        } else {
            assert(object.position.x == 960 && object.position.y == 240);
            assert(p[0] == 240 && p[2] == 6);
        }
    }

    // Re-entry still stops motion, but does not set up a second group.
    fighter.hp = 123;
    fighter.speed.x = 11;
    fighter.SetAction(740);
    assert(!fighter.speed.x && fighter.hp == 123 && objects.size() == 16);
    g_BackgroundManager = 0;
}

} // namespace
