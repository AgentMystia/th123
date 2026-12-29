#pragma once

namespace {

void PrepareMarisa(Marisa& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(6, 0);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.hp = 8000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.recharge_delay = 0;
}

void TestMarisaOrbitTimers() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.hit_stop = 1;
    fighter.orbit_time = 300;
    fighter.orbit_speed = 3;
    fighter.orbit_attack_time = 6;
    fighter.orbit_mode = 1;
    SeedRandom(5489);
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 106);
    assert(fighter.orbit_time == 299 && fighter.orbit_attack_time == 5);
    assert(fighter.orbit_mode >= 2 && fighter.orbit_mode <= 5);
    assert(fighter.orbit_speed == 12 && fighter.orbit_angle == -12 && !fighter.frame_time);

    fighter.orbit_mode = 8;
    fighter.hit_stop = 0;
    fighter.time_stop = 1;
    fighter.Update();
    assert(fighter.orbit_time == 298 && fighter.orbit_attack_time == 4);
    assert(fighter.orbit_speed == 11.9f && !fighter.frame_time);
    fighter.orbit_mode = 50;
    fighter.Update();
    assert(fighter.orbit_time == 298 && fighter.orbit_attack_time == 4 &&
           fighter.orbit_speed == 12);
    fighter.orbit_mode = 8;
    fighter.orbit_attack_time = 1;
    fighter.Update();
    assert(!fighter.orbit_mode && !fighter.orbit_attack_time && fighter.orbit_time == 297);
    fighter.orbit_time = 0;
    fighter.Update();
    assert(!fighter.orbit_angle && !fighter.orbit_speed);
}

void TestMarisaOrbitActivation() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(615);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.orbit_time == 600 && !fighter.orbit_mode);
    assert(fighter.objects->Active().size() == 12);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(first.action == 865 && !first.parameters[0] && !first.parameters[2]);
    assert(first.position.x == 640 && first.position.y == 100 && first.layer == -1);
    assert(last.action == 848 && last.parameters[0] >= 345 && last.parameters[0] < 385);
    assert(last.parameters[1] == 13 && last.parameters[2] == 2 && last.layer == -1);

    // Recasting before expiry skips startup and fixes the orbit's center.
    fighter.SetAction(Character::kIdle);
    fighter.SetAction(615);
    assert(fighter.sequence == 1);
    BeforeNextFrame(fighter, 5);
    fighter.position.x = 485;
    fighter.position.y = 0;
    fighter.Update();
    assert(fighter.orbit_mode == 50 && fighter.orbit_time == 600);
    assert(fighter.orbit_center.x == 485 && fighter.orbit_center.y == 100);
    const CharacterObject& recast = *fighter.objects->Active().back();
    assert(recast.action == 865 && recast.parameters[1] == 15 && recast.parameters[2] == 22);
}

void TestMarisaDashAndFlight() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(Character::kEscapeForward);
    fighter.direction = -1;
    effects.calls = 0;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 7.5f && fighter.preserve_speed);
    assert(effects.calls == 3 && effects.last_id == 124 && effects.last_direction == -1);
    fighter.sequence_time = 15;
    fighter.action_data[0] = 15;
    fighter.Update();
    assert(fighter.action == Character::kDashStop);

    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(i ? 217 : Character::kFlight);
        fighter.position.y = 150;
        fighter.SetSequence(1);
        fighter.sequence_time = 0;
        fighter.input.buttons[3] = 1;
        fighter.weather = 1;
        fighter.spirit = 1000;
        effects.calls = 0;
        fighter.Update();
        assert(effects.last_id == 125 && effects.calls == 1);
        assert(fighter.spirit == (i ? 985 : 990));
    }
}

void TestMarisaBroomRide() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(500);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.orbit_time == 0 && !fighter.skill_index && fighter.speed.x == 20);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.recharge_delay == 120);
    const CharacterObject& broom = *fighter.objects->Active().back();
    assert(broom.action == 849 && broom.position.x == 749 && broom.position.y == 84);
    effects.Check(fighter, 128, 840, 0, -1);
    fighter.collision = Character::kParried;
    fighter.Update();
    assert(fighter.sequence == 1);
    const CharacterObject& dust = *fighter.objects->Active().back();
    assert(dust.action == 810 && dust.position.x == 545 && dust.position.y == 100);
    assert(dust.parameters[0] >= 150 && dust.parameters[0] < 210 && dust.parameters[1] == 15);
    fighter.collision = Character::kBlocked;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == -5 && fighter.speed.y == 10);
    assert(fighter.gravity.y == 0.35f);
    fighter.SetSequence(1);
    fighter.sequence_time = 21;
    fighter.Update();
    assert(fighter.action == 504 && fighter.speed.x == 10 && fighter.speed.y == 10);
}

void TestMarisaAirStrikes() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.direction = -1;
    for (int downward = 0; downward < 2; ++downward) {
        fighter.position.y = 240;
        fighter.SetAction(307 + downward);
        fighter.input.buttons[0] = 0;
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(!fighter.charging && fighter.collision == Character::kNoContact);
        const CharacterObject& star = *fighter.objects->Active().back();
        assert(star.action == 848 && star.parameters[0] == (downward ? 60 : 0));
        assert(star.parameters[1] == downward && star.parameters[2] == 1);
        assert(star.position.x == (downward ? 610 : 573));
        assert(star.position.y == (downward ? 270 : 350));

        fighter.SetAction(Character::kIdle);
        fighter.SetAction(307 + downward);
        fighter.input.buttons[0] = 1;
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.sequence == 1);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        const CharacterObject& bolt = *fighter.objects->Active().back();
        assert(bolt.action == 804 && bolt.direction == -1);
        assert(bolt.parameters[0] == (downward ? 60 : 0) && bolt.parameters[1] == 20);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        assert(bolt.parameters[2] == 0);
#endif
        assert(fighter.collision == Character::kHitContact);
        assert(fighter.speed.x == (downward ? -4 : -8));
        assert(fighter.speed.y == (downward ? 8 : 7) && fighter.gravity.y == 0.5f);
    }
}

void TestMarisaBottleSpread() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(612);
    fighter.SetSequence(2);
    BeforeNextFrame(fighter, 2);
    SeedRandom(5489);
    fighter.Update();
    const std::list<CharacterObject*>& bottles = fighter.objects->Active();
    assert(bottles.size() == 5);
    int index = 0;
    for (std::list<CharacterObject*>::const_iterator it = bottles.begin();
         it != bottles.end(); ++it, ++index) {
        const CharacterObject& bottle = **it;
        const float base = 2 + index * 4.5f;
        assert(bottle.action == 862 && bottle.parameters[2] == 0);
        assert(bottle.parameters[0] >= base && bottle.parameters[0] < base + 2);
        assert(bottle.parameters[1] == 3 + index * 1.5f);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        assert(bottle.parameters[3] == 0);
#endif
    }
}

void TestMarisaRisingStrike() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    // The release window checks the frame before advancing. The charge
    // marker uses the sequence timer after the advance, even on release.
    for (short frame = 1; frame <= 2; ++frame) {
        fighter.SetAction(Character::kIdle);
        fighter.SetAction(302);
        fighter.SetSequence(1);
        fighter.SetFrame(frame);
        fighter.sequence_time = 1;
        fighter.input.buttons[0] = 0;
        effects.calls = 0;
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.sequence_time == 2);
        assert(fighter.charging == (frame == 2));
        assert(effects.calls == 1);
        effects.Check(fighter, 62, fighter.position.x, fighter.position.y + 68, 1);
    }

    fighter.SetAction(Character::kIdle);
    fighter.SetAction(302);
    fighter.input.buttons[0] = 0;
    fighter.SetSequence(1);
    fighter.Update();
    assert(!fighter.charging && fighter.sequence == 2);
    fighter.Update();
    assert(fighter.speed.x == 15.5f && fighter.speed.y == 4.0f - 0.55f);
    assert(fighter.gravity.y == 0.55f);

    fighter.SetAction(Character::kIdle);
    fighter.SetAction(302);
    fighter.SetSequence(1);
    fighter.input.buttons[0] = 1;
    fighter.sequence_time = 13;
    fighter.Update();
    assert(fighter.sequence == 3);
    fighter.Update();
    assert(fighter.speed.x == 18.5f && fighter.speed.y == 7.5f - 0.55f);
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.speed.x == 5 && !fighter.speed.y);
}

void TestMarisaSteering() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(603);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& startup = *fighter.objects->Active().front();
    assert(startup.action == 853 && startup.parameters[2] == 10);
    fighter.objects->ClearObjects();
    fighter.position.y = 240;
    fighter.SetSequence(1);
    fighter.SetFrame(4);
    fighter.speed.y = 9;
    fighter.gravity.y = 0.75f;
    fighter.Update();
    assert(fighter.speed.y == 8.25f);
    fighter.SetSequence(2);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 3 && fighter.action_values[0] == 60);
    const std::list<CharacterObject*>& layers = fighter.objects->Active();
    int layer = 0;
    for (std::list<CharacterObject*>::const_iterator it = layers.begin();
         it != layers.end(); ++it) {
        assert((*it)->action == 853 && (*it)->parameters[0] == 60);
        assert((*it)->parameters[2] == layer);
        layer += 2;
    }

    fighter.SetSequence(3);
    fighter.sequence_time = 89;
    fighter.Update();
    assert(layers.size() == 3 && fighter.action_values[0] == 60);
    assert(fighter.sequence_time == 90);
    fighter.input.vertical = -1;
    fighter.Update();
    assert(layers.size() == 4 && layers.back()->parameters[2] == 5);
    assert(layers.back()->parameters[0] == 60 && fighter.action_values[0] == 59.8f);
    assert(fighter.speed.x < 0 && fighter.speed.y > 0);
    fighter.input.vertical = 0;
    fighter.input.horizontal = -1;
    fighter.sequence_time = 100;
    fighter.Update();
    assert(layers.size() == 4 && fighter.action_values[0] == 60);
    fighter.sequence_time = 121;
    fighter.Update();
    assert(fighter.sequence == 4);
    fighter.position.y = 0;
    fighter.speed.y = -2;
    fighter.Update();
    assert(fighter.sequence == 6 && !fighter.speed.x && !fighter.speed.y);

    // Grounded recovery still checks the ledge. Losing footing must not
    // interrupt the two-frame background refresh on this tick.
    fighter.background_time = 0;
    fighter.background_index = 0;
    fighter.position.y = 120;
    fighter.Update();
    assert(fighter.action == Character::kFalling && fighter.gravity.y == 0.5f);
    assert(fighter.background_index == 5 && fighter.background_time == 2);
}

void CheckMarisaVolley(int level, bool air) {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    const int count[] = {3, 3, 4, 5};
    const int delay[] = {180, 150, 120, 120};
    const int recovery[] = {150, 150, 120, 90};
    const float spacing = level >= 2 ? 40.0f : 45.0f;
    g_Difficulty = level;
    fighter.SetAction(air ? 721 : 720);
    fighter.position.y = air ? 200.0f : 0.0f;
    BeforeNextSequence(fighter, air ? 3 : 1);
    fighter.sequence_time = 79;
    fighter.Update();
    assert(fighter.action_data[0] == delay[level] && fighter.action_values[0] == count[level]);
    assert(fighter.action_values[1] == spacing);
    fighter.sequence_time = delay[level] - 30;
    fighter.Update();
    const std::list<CharacterObject*>& active = fighter.objects->Active();
    assert(active.size() == 1 && active.front()->action == 970);
    fighter.sequence_time = delay[level];
    fighter.Update();
    assert(fighter.sequence == (air ? 4 : 2));
    if (air) {
        BeforeNextSequence(fighter, 5);
    } else {
        BeforeNextFrame(fighter, 2);
    }
    fighter.Update();
    assert(fighter.action_data[0] == recovery[level]);
    assert(active.size() == static_cast<unsigned>(1 + count[level]));
    const float first = fighter.aim_angle - (count[level] - 1) * spacing * 0.5f;
    std::list<CharacterObject*>::const_iterator it = active.begin();
    ++it;
    for (int i = 0; i < count[level]; ++i, ++it) {
        const CharacterObject& star = **it;
        assert(star.action == 910 && star.parameters[2] == 0);
        assert(star.parameters[0] == first + i * spacing);
        assert(star.parameters[1] >= 8 && star.parameters[1] < 10);
    }
    if (air) {
        assert(fighter.speed.x == -6 && fighter.speed.y == 10 && fighter.gravity.y == 0.35f);
    }
}

void TestMarisaStoryVolley() {
    const int previous = g_Difficulty;
    for (int i = 0; i < 4; ++i) {
        CheckMarisaVolley(i, false);
        CheckMarisaVolley(i, true);
    }
    g_Difficulty = previous;
}

void CheckMarisaRise(short action, char level, float power, float vx, float vy) {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    fighter.SetAction(action);
    fighter.skill_levels[fighter.skill_index] = level;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.recharge_delay == 120 && fighter.card_gauge == 50);
    assert(fighter.speed.x == vx && fighter.speed.y == vy);
    const CharacterObject& column = *fighter.objects->Active().back();
    assert(column.action == 849 && column.parameters[0] == -85);
    assert(!column.parameters[1] && column.parameters[2] == power);
    assert(column.position.x == 701 && column.position.y == 232);
    if (action >= 525) {
        assert(fighter.gravity.y == 0.5f && fighter.collision == Character::kHitContact);
    } else {
        assert(fighter.gravity.y == 0.6f);
    }
}

void TestMarisaRiseLevels() {
    CheckMarisaRise(520, 1, 1, 12.5f, 17.5f);
    CheckMarisaRise(521, 1, 1, 15, 25);
    CheckMarisaRise(525, 1, 3, 7, 17.5f);
    CheckMarisaRise(525, 2, 4, 7, 17.5f);
    CheckMarisaRise(525, 3, 4, 7, 17.5f);
    CheckMarisaRise(525, 4, 5, 7, 17.5f);
    CheckMarisaRise(526, 2, 3, 25, 20);
    CheckMarisaRise(526, 3, 4, 25, 20);
    CheckMarisaRise(526, 4, 4, 25, 20);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    CheckMarisaRise(526, 5, 4, 25, 20);
#endif
}

void TestMarisaAirShotLanding() {
    Setup setup(kMarisa);
    Marisa fighter(&setup);
    PrepareMarisa(fighter);
    EffectTrace effects;
    const short shots[] = {404, 406, 414, 415, 416};
    const short landing[] = {3, 3, 5, 6, 1};
    for (int i = 0; i < 5; ++i) {
        fighter.SetAction(shots[i]);
        fighter.air_moves = 2;
        fighter.speed.x = 4;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.sequence == landing[i]);
        assert(!fighter.position.y && !fighter.speed.x && !fighter.speed.y);
        assert(fighter.air_moves == (shots[i] == 416 ? 2 : 0));
    }
    fighter.position.y = 300;
    for (int charged = 0; charged < 2; ++charged) {
        fighter.SetAction(415);
        fighter.SetSequence(2);
        fighter.SetFrame(2);
        fighter.action_data[4] = static_cast<short>(charged);
        fighter.spirit = 1000;
        fighter.Update();
        assert(fighter.spirit == 800);
        const CharacterObject& spread = *fighter.objects->Active().back();
        assert(spread.action == 803 && spread.direction == 1);
        assert(spread.position.x == 688 && spread.position.y == 404);
        assert(spread.parameters[0] == 0 && spread.parameters[1] == 2 && spread.parameters[2] == 4);
    }
}

void TestMarisaUpdate() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    TestMarisaOrbitTimers();
    TestMarisaOrbitActivation();
    TestMarisaDashAndFlight();
    TestMarisaBroomRide();
    TestMarisaAirStrikes();
    TestMarisaBottleSpread();
    TestMarisaRisingStrike();
    TestMarisaSteering();
    TestMarisaStoryVolley();
    TestMarisaRiseLevels();
    TestMarisaAirShotLanding();
    g_BackgroundManager = 0;
}

} // namespace
