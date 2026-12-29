#pragma once

namespace {

void TestAyaWindTimers() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.hp = 8000;
    fighter.hit_stop = 1;
    fighter.speed_boost_time = 2;
    fighter.crosswind_time = 4;
    fighter.card_gain_scale = 1;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 101 && !fighter.frame_time);
    assert(fighter.speed_boost_time == 1 && fighter.crosswind_time == 3);
    assert(!fighter.card_gain_scale && fighter.horizontal_scale == 2);
    fighter.hit_stop = 0;
    fighter.time_stop = 2;
    fighter.hp = 0;
    fighter.Update();
    assert(!fighter.speed_boost_time && !fighter.crosswind_time && !fighter.frame_time);

    // The air-skill lock is checked even during time stop. The whole chain,
    // including the redirection action, keeps the lock when near the floor.
    fighter.hp = 8000;
    fighter.position.y = fighter.GroundHeight();
    fighter.attack_frame->frame_flags = 0;
    for (short action = 524; action <= 530; ++action) {
        fighter.action = action;
        fighter.skill_105_locked = 1;
        fighter.Update();
        assert(fighter.skill_105_locked == (action >= 525 && action <= 529));
    }
    fighter.attack_frame->frame_flags = CharacterFrameData::kAirborne;
    fighter.skill_105_locked = 1;
    fighter.Update();
    assert(fighter.skill_105_locked);
    fighter.attack_frame->frame_flags = 0;
    fighter.position.y += 100;
    fighter.Update();
    assert(fighter.skill_105_locked);
}

void TestAyaDiveSpeed() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    fighter.SetAction(307);
    fighter.position.y = 200;
    fighter.action_values[0] = 7;
    fighter.action_values[4] = 0;
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.frame == 4 && fighter.action_values[0] == 5.5f);
    assert(fighter.action_values[4] == 6);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.frame == 7 && fighter.action_values[0] == 4);
    BeforeNextFrame(fighter, 8);
    fighter.Update();
    assert(fighter.frame == 8 && fighter.action_values[0] == 4);
    assert(fighter.gravity.y == 0.6f);
}

void TestAyaRushAndRebound() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.recharge_delay = 0;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.SetAction(520);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.speed.x == 25 && !fighter.speed.y);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.recharge_delay == 120);
    const CharacterObject& rush = *fighter.objects->Active().back();
    assert(rush.action == 815 && rush.position.x == 640 && rush.position.y == 45);
    assert(!rush.parameters[0]);
    effects.Check(fighter, 127, 640, 0, -1);
    fighter.collision = AttackObject::kBlocked;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == -8 && fighter.speed.y == 12.5f);
    fighter.Update();
    assert(fighter.speed.x == -7.85f && fighter.speed.y == 12);
    fighter.speed.y = 0;
    fighter.Update();
    assert(fighter.sequence == 5 && !fighter.speed.x && !fighter.speed.y);

    fighter.SetAction(522);
    fighter.position.y = 150;
    fighter.SetSequence(1);
    fighter.speed.x = 24;
    fighter.sequence_time = 20;
    fighter.Update();
    assert(fighter.sequence == 4 && fighter.speed.x == 12);
    assert(fighter.collision == AttackObject::kHitContact);
}

void TestAyaSkillLandings() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.y = 180;
    fighter.SetAction(507);
    BeforeNextFrame(fighter, 8);
    fighter.Update();
    assert(fighter.gravity.y == 0.5f);
    fighter.SetAction(562);
    BeforeNextFrame(fighter, 14);
    fighter.Update();
    assert(fighter.gravity.y == 0.5f);
    fighter.position.y = 0;
    fighter.speed.y = -5;
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.speed.y);

    fighter.SetAction(525);
    fighter.SetSequence(1);
    fighter.speed.x = 30;
    fighter.speed.y = 8;
    fighter.sequence_time = 30;
    fighter.collision = AttackObject::kNoContact;
    fighter.Update();
    assert(fighter.sequence == 3 && fighter.speed.x == 15 && fighter.speed.y == 8);

    // The air flurry keeps its current gravity until its animation ends.
    fighter.position.y = 180;
    fighter.SetAction(567);
    fighter.gravity.y = 0.2f;
    fighter.Update();
    assert(fighter.action == 567 && fighter.gravity.y == 0.2f);
    BeforeNextSequence(fighter, 16);
    fighter.Update();
    assert(fighter.action == Character::kFalling && fighter.gravity.y == 0.6f);

    // Both a timed block and the normal sequence boundary apply the rebound.
    for (int blocked = 0; blocked < 2; ++blocked) {
        fighter.SetAction(550);
        fighter.position.y = 180;
        fighter.SetSequence(4);
        if (blocked) {
            fighter.collision = AttackObject::kBlocked;
            fighter.sequence_time = 7;
        } else {
            fighter.collision = AttackObject::kNoContact;
            BeforeNextSequence(fighter, 5);
        }
        fighter.Update();
        assert(fighter.sequence == 5);
        assert(fighter.speed.x == -6 && fighter.speed.y == 6 && fighter.gravity.y == 0.4f);
    }
}

void TestAyaRedirect() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 540;
    fighter.position.y = 150;
    fighter.direction = 1;
    fighter.skill_levels[5] = 2;
    fighter.SetAction(527);
    fighter.SetSequence(1);
    fighter.sequence_time = 19;
    fighter.input.horizontal = -1;
    fighter.input.vertical = -1;
    fighter.input.buttons[0] = 1;
    fighter.Update();
    assert(fighter.action == 527 && fighter.sequence_time == 20);
    fighter.Update();
    assert(fighter.action == 529 && fighter.direction == -1 && fighter.action_data[0] == 1);
    assert(!fighter.action_data[4]);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.sequence == 4);
    const CharacterObject& follow = *fighter.objects->Active().back();
    assert(follow.action == 816 && follow.position.y == fighter.position.y);
    assert(follow.parameters[0] == -45 && follow.parameters[1] == 100);

    // Level 2 allows one more turn. Level 4 allows two.
    fighter.input.horizontal = 0;
    fighter.input.vertical = 1;
    fighter.SetSequence(5);
    fighter.sequence_time = 10;
    fighter.Update();
    assert(!fighter.sequence && fighter.action_data[0] == -2 && fighter.action_data[4] == 1);
    fighter.SetSequence(5);
    fighter.sequence_time = 10;
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.action_data[4] == 1);
    fighter.skill_levels[5] = 4;
    fighter.Update();
    assert(!fighter.sequence && fighter.action_data[4] == 2);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.sequence == 13 && fighter.objects->Active().back()->parameters[0] == 90);

    // Every direction accepted by 529 has its own follow-up sequence.
    static const int sequences[] = {13, 7, 1, 4, 10};
    static const int heights[] = {100, 100, 80, 100, 120};
    for (short turn = -2; turn <= 2; ++turn) {
        fighter.SetSequence(0);
        fighter.action_data[0] = turn;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == sequences[turn + 2]);
        const CharacterObject& slash = *fighter.objects->Active().back();
        assert(slash.action == 816 && slash.parameters[0] == -45 * turn);
        assert(slash.position.y == fighter.position.y);
        assert(slash.parameters[1] == heights[turn + 2] && !slash.parameters[2]);
    }
}

void TestAyaFeathers() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.skill_levels[11] = 4;
    fighter.recharge_delay = 0;
    fighter.SetAction(570);
    BeforeNextFrame(fighter, 6);
    SeedRandom(5489);
    fighter.Update();
    assert(fighter.recharge_delay == 60 && fighter.objects->Active().size() == 8);
    const CharacterObject& first = *fighter.objects->Active().front();
    assert(first.action == 827 && !first.parameters[2]);
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(last.parameters[2] == 1 && last.parameters[0] <= -85 && last.parameters[0] >= -94);
    assert(last.parameters[1] >= 35 && last.parameters[1] <= 44);
    assert(last.position.x <= 740 && last.position.x >= 541);
    fighter.stored_feathers = 4;
    fighter.SetAction(571);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.recharge_delay == 120 && fighter.objects->Active().size() == 19);
    const CharacterObject& end = *fighter.objects->Active().back();
    assert(end.action == 827 && end.parameters[2] == 2 && end.parameters[0] >= 324);
    assert(end.parameters[0] <= 333 && fighter.stored_feathers == 4);
}

void TestAyaWindSpells() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(3, 0);
    fighter.auxiliary_textures[2] = 222;
    fighter.SetAction(602);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.crosswind_time == 300 && fighter.background_time == 2);
    assert(fighter.objects->Active().back()->action == 852);
    fighter.SetAction(607);
    BeforeNextFrame(fighter, 8);
    fighter.Update();
    assert(fighter.speed_boost_time == 360 && fighter.objects->Active().back()->action == 857);
    fighter.SetAction(657);
    BeforeNextFrame(fighter, 8);
    fighter.Update();
    assert(fighter.speed_boost_time == 450 && fighter.objects->Active().back()->action == 857);

    fighter.SetAction(603);
    fighter.position.y = 200;
    fighter.speed.y = 10;
    fighter.gravity.y = 0.8f;
    fighter.sequence_time = 40;
    fighter.Update();
    assert(!fighter.sequence && fighter.sequence_time == 41 && fighter.speed.y == 10);
    fighter.SetSequence(1);
    fighter.sequence_time = 39;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.sequence_time == 40 && fighter.speed.y == 10);
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time);
    fighter.Update();
    assert(fighter.speed.y == 9.2f);

    // Action 606 locks on hit. The first tick aims Y at Aya's old height,
    // then the following tick switches both axes to the opponent.
    Aya target(&setup);
    Prepare(target);
    fighter.opponent = &target;
    target.position.x = 960;
    target.position.y = 240;
    fighter.position.x = 480;
    fighter.position.y = 40;
    fighter.SetAction(606);
    fighter.SetSequence(1);
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.position.x == 960 && fighter.position.y == 240);
    assert(g_Camera.lock_x && g_Camera.lock_y && g_Camera.lock_scale);
    assert(g_Camera.fixed_position.y == 40 && g_Camera.fixed_scale == 0.5f);
    fighter.sequence_time = 60;
    fighter.Update();
    assert(fighter.sequence == 6 && g_Camera.fixed_position.y == 240);
    fighter.input.horizontal = 1;
    fighter.Update();
    assert(fighter.action_values[0] == 1 && fighter.speed.y == 0.9f);
    assert(fighter.action_data[0] == 41 && fighter.action_data[1] == 1);
    fighter.input.horizontal = -1;
    fighter.Update();
    assert(fighter.action_values[0] == -1 && fighter.speed.y > 1.7f);
    // Two independent timers emit from alternating sides. The first shortens
    // by four ticks per crossing and the delayed one by two.
    for (short i = 0; i < 2; ++i) {
        fighter.sequence_time = 30;
        fighter.action_data[0] = fighter.action_data[2] = 1;
        fighter.action_data[1] = fighter.action_data[3] = i;
        size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 2);
        std::list<CharacterObject*>::const_reverse_iterator shots =
            fighter.objects->Active().rbegin();
        const CharacterObject& delayed = **shots++;
        const CharacterObject& crossing = **shots;
        assert(crossing.action == 856 && delayed.action == 856);
        assert(crossing.parameters[1] == 180 && crossing.parameters[2] == 1);
        assert(delayed.parameters[1] == 150 + i && delayed.parameters[2] == 3);
        assert(crossing.direction == (i ? 1 : -1) && delayed.direction == crossing.direction);
        assert(crossing.position.x == (i ? -100 : 1380));
        assert(delayed.position.x == crossing.position.x);
        assert(fighter.action_data[0] == 45 - 4 * (i + 1));
        assert(fighter.action_data[2] == 25 - 2 * (i + 1));
    }
    fighter.sequence_time = 300;
    fighter.Update();
    assert(fighter.sequence == 7 && fighter.objects->Active().back()->parameters[2] == 4);
    fighter.position.y = 1400;
    fighter.sequence_time = 40;
    fighter.Update();
    assert(fighter.sequence == 8 && fighter.position.y == 1280 && fighter.speed.y == -30);
    assert(!g_Camera.lock_x && !g_Camera.lock_y && !g_Camera.lock_scale);
    fighter.opponent = &fighter;
    g_BackgroundManager = 0;
}

void TestAyaStoryRings() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    int saved = g_Difficulty;
    for (int air = 0; air < 2; ++air) {
        for (int difficulty = 0; difficulty < 4; ++difficulty) {
            g_Difficulty = difficulty;
            fighter.direction = 1;
            fighter.position.y = air ? 120.0f : 0.0f;
            fighter.SetAction(air ? 721 : 720);
            if (air) {
                fighter.SetSequence(3);
            }
            BeforeNextFrame(fighter, 8);
            const size_t start = fighter.objects->Active().size();
            fighter.Update();
            const int total = (3 + difficulty) * (difficulty == 3 ? 3 : 2);
            assert(fighter.objects->Active().size() == start + total);
            const CharacterObject& shot = *fighter.objects->Active().back();
            assert(shot.action == 901 && shot.direction == -1 && shot.parameters[1] == 6);
            assert(shot.position.y == fighter.position.y + 100);
        }
    }
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.SetAction(740);
    BeforeNextSequence(fighter, 1);
    const size_t initial = fighter.objects->Active().size();
    fighter.Update();
    assert(fighter.direction == -1 && fighter.objects->Active().size() == initial + 3);
    assert(fighter.action_data[2] == 60 && fighter.action_data[4] == 60);
    fighter.position.y = 200;
    fighter.action_data[2] = 1;
    fighter.Update();
    assert(fighter.action_data[2] == 55 && fighter.action_data[3] == 61);
    const CharacterObject& gust = *fighter.objects->Active().back();
    assert(gust.action == 903 && gust.parameters[2] == 1);
    assert(gust.parameters[1] >= 60 && gust.parameters[1] < 90);
    assert(gust.position.x >= -1090 && gust.position.x < -980);
    assert(gust.position.y >= 180 && gust.position.y <= 420);
    fighter.action_data[2] = 1;
    fighter.action_data[4] = 15;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.action_data[3] && fighter.action_data[4] == 60);
    g_Difficulty = saved;
}

void TestAyaLoopingJump() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    LoopJump(fighter);
    assert(fighter.speed.x == 8 && fighter.speed.y == 18);
    assert(fighter.gravity.y == 0.75f && !fighter.preserve_speed);
}

void TestAyaUpdate() {
    TestAyaLoopingJump();
    TestAyaWindTimers();
    TestAyaDiveSpeed();
    TestAyaRushAndRebound();
    TestAyaSkillLandings();
    TestAyaRedirect();
    TestAyaFeathers();
    TestAyaWindSpells();
    TestAyaStoryRings();
}

} // namespace
