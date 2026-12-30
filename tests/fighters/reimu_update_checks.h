#pragma once

namespace {

void PrepareReimu(Reimu& fighter, Reimu& target) {
    Prepare(fighter);
    fighter.opponent = &target;
    fighter.objects->ClearObjects();
    fighter.auxiliary_textures.assign(8, 0);
    fighter.direction = 1;
    fighter.position.x = 400;
    fighter.position.y = 0;
    fighter.round_score = 0;
    fighter.hp = 10000;
    fighter.spirit = 1000;
    fighter.recharge_delay = 0;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    fighter.weather = Character::kNoWeather;
    fighter.weather_bounce = false;
    fighter.airborne = false;
    fighter.hit_stop = 0;
    fighter.time_stop = 0;
    fighter.collision = AttackObject::kNoContact;
    std::memset(&fighter.input, 0, sizeof(fighter.input));
    std::memset(fighter.skill_levels, 0, sizeof(fighter.skill_levels));
    std::memset(fighter.counters, 0, sizeof(fighter.counters));
    target.hp = 10000;
    target.time_stop = 0;
    target.round_score = 0;
    target.position.x = 800;
    target.position.y = 0;
}

void CheckReimuMovement(Reimu& fighter, Reimu& target) {
    PrepareReimu(fighter, target);
    fighter.hit_stop = 1;
    fighter.skill_106_active = true;
    fighter.SetAction(545);
    fighter.Update();
    assert(fighter.skill_106_active && !fighter.sequence_time);
    fighter.SetAction(Character::kIdle);
    fighter.Update();
    assert(!fighter.skill_106_active && !fighter.sequence_time);
    assert(fighter.center_x == 0 && fighter.center_y == 85);
    fighter.hit_stop = 0;

    // Without a weather bounce the two knockdowns shake by different amounts.
    for (short action = 71; action <= 75; action += 4) {
        fighter.SetAction(action);
        fighter.position.y = 0;
        fighter.speed.y = -3;
        g_Camera.shake_amplitude = 0;
        fighter.Update();
        assert(fighter.action == 97 && g_Camera.shake_amplitude == (action == 71 ? 2 : 5));
    }

    // The two rolls share a vertical launch but take opposite directions.
    for (short action = 197; action <= 198; ++action) {
        fighter.SetAction(action);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.speed.x == (action == 197 ? 12.5f : -12.5f));
        assert(fighter.speed.y == 4.5f && fighter.gravity.y == 0.35f);
    }
    LoopJump(fighter);
    assert(fighter.speed.x == 3 && fighter.speed.y == 6.5f);

    // The normal and the dash strike clear the slide flag on different frames.
    const short strikes[] = {300, 320, 330, 321};
    for (int i = 0; i < 4; ++i) {
        fighter.SetAction(strikes[i]);
        fighter.position.y = 0;
        fighter.preserve_speed = true;
        fighter.speed.x = 5;
        BeforeNextFrame(fighter, i == 3 ? 2 : 3);
        fighter.Update();
        assert(!fighter.preserve_speed && fighter.speed.x == (i == 3 ? 0.0f : 4.5f));
    }
}

void CheckReimuAmulets(Reimu& fighter, Reimu& target) {
    PrepareReimu(fighter, target);
    fighter.SetAction(400);
    fighter.charging = 0;
    BeforeNextSequence(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1 && fighter.action_data[1] == 1);
    const CharacterObject& first = *fighter.objects->Active().front();
    assert(first.action == 800 && first.parameters[0] == -10 && first.parameters[1] == 15);
    assert(first.position.x == 514 && first.position.y == 96);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 45 && fighter.card_gauge == 10);
    for (int i = 0; i < 12; ++i) {
        fighter.Update();
    }
    assert(fighter.objects->Active().size() == 5);
    assert(fighter.objects->Active().back()->parameters[0] == 10);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);

    PrepareReimu(fighter, target);
    fighter.SetAction(401);
    fighter.input.buttons[1] = 1;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.sequence == 4 && fighter.objects->Active().empty());
    BeforeNextSequence(fighter, 6);
    SeedRandom(37);
    fighter.Update();
    assert(fighter.aim_angle == -35 && fighter.action_data[2] == -40);
    assert(fighter.objects->Active().size() == 2);
    assert(fighter.spirit == 800 && fighter.card_gauge == 10);

    PrepareReimu(fighter, target);
    fighter.SetAction(406);
    fighter.position.y = 0;
    fighter.speed.y = -1;
    fighter.air_moves = 2;
    fighter.action_data[0] = 7;
    fighter.Update();
    assert(fighter.sequence == 8 && !fighter.air_moves && !fighter.action_data[0]);
    assert(fighter.objects->Active().empty() && !fighter.speed.y);
}

void CheckReimuFans(Reimu& fighter, Reimu& target) {
    // Only the grounded heavy version omits the level bonus on shot four.
    const short actions[] = {505, 506, 507, 508};
    const float last_speeds[] = {28, 30, 28, 33};
    for (int i = 0; i < 4; ++i) {
        PrepareReimu(fighter, target);
        fighter.skill_levels[4] = 4;
        fighter.SetAction(actions[i]);
        fighter.position.y = i >= 2 ? 100.0f : 0.0f;
        fighter.SetSequence(2);
        fighter.SetFrame(i < 2 ? 2 : 1);
        fighter.action_data[3] = 1;
        fighter.Update();
        assert(fighter.spirit == 800 && fighter.card_gauge == 50);
        assert(fighter.objects->Active().size() == 4);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(first.action == 811 && first.parameters[0] == 15);
        assert(first.parameters[1] == (i % 2 ? 33 : 28));
        assert(last.parameters[0] == -15 && last.parameters[1] == last_speeds[i]);
        fighter.Update();
        assert(fighter.objects->Active().size() == 4 && fighter.spirit == 800);
        fighter.SetSequence(3);
        const int frames = i < 2 ? 20 : 30;
        fighter.sequence_time = frames - 1;
        fighter.Update();
        assert(fighter.sequence == 3 && fighter.sequence_time == frames);
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.sequence_time);
    }

    PrepareReimu(fighter, target);
    fighter.SetAction(500);
    fighter.skill_levels[0] = 2;
    fighter.input.buttons[1] = 4;
    fighter.SetSequence(1);
    fighter.sequence_time = 23;
    fighter.Update();
    assert(!fighter.action_data[3] && fighter.charging);
    fighter.Update();
    assert(fighter.action_data[3] == 1 && fighter.charging);
    fighter.input.buttons[1] = 0;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.charging);
    fighter.SetFrame(2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 4);
    assert(fighter.objects->Active().front()->parameters[0] == 20);
    assert(fighter.objects->Active().back()->parameters[0] == -40);
}

void CheckReimuKicks(Reimu& fighter, Reimu& target) {
    for (short action = 560; action <= 561; ++action) {
        PrepareReimu(fighter, target);
        fighter.skill_levels[3] = 4;
        fighter.SetAction(action);
        fighter.strike_immunity = 0;
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.strike_immunity == (action == 560 ? 2 : 0));
        assert(fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front()->action == 825);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.speed.x == 4.5f && fighter.speed.y == (action == 560 ? 14.0f : 22.5f));
        assert(fighter.gravity.y == 0.75f && fighter.card_gauge == 50);
        assert(fighter.spirit == 800 && fighter.recharge_delay == 120);
    }

    for (short action = 565; action <= 566; ++action) {
        PrepareReimu(fighter, target);
        fighter.skill_levels[7] = 4;
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.sequence_time = 9;
        fighter.input.buttons[action == 565 ? 1 : 2] = 1;
        fighter.Update();
        assert(fighter.action_data[2] == 9 && fighter.sequence == 1);
        fighter.input.buttons[action == 565 ? 1 : 2] = 0;
        fighter.Update();
        assert(fighter.action_data[2] == 8 && fighter.sequence == 2);
        fighter.SetSequence(4);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        assert(fighter.sequence == 7 && fighter.collision_limit == 1);
        assert(fighter.speed.y == 10 && fighter.gravity.y == 0.5f);
    }
}

void CheckReimuFantasyNature(Reimu& fighter, Reimu& target) {
    PrepareReimu(fighter, target);
    fighter.SetAction(619);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.fantasy_time == 900 && !fighter.fantasy_hits && !fighter.fantasy_hit_locked);
    assert(fighter.objects->Active().size() == 7);
    int i = 0;
    for (std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, ++i) {
        assert((*it)->action == 869 && (*it)->parameters[3] == i);
        assert((*it)->position.y == 150);
    }

    // Repeated ticks on one collision add a single hit, including during hit stop.
    fighter.SetAction(300);
    fighter.hit_stop = 1;
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    fighter.Update();
    assert(fighter.fantasy_hits == 1 && fighter.fantasy_hit_locked);
    assert(fighter.fantasy_time == 898 && !fighter.frame_time);
    fighter.SetAction(321);
    fighter.collision = AttackObject::kArmoredHit;
    fighter.Update();
    assert(fighter.fantasy_hits == 2);
    fighter.SetAction(400);
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.fantasy_hits == 2);

    // Both players have won a round. Only the seventh contact plays the cue.
    fighter.SetAction(300);
    fighter.fantasy_hits = 6;
    fighter.round_score = target.round_score = 1;
    fighter.collision = AttackObject::kHitContact;
    stage_track_play_calls = 0;
    allow_stage_track_play = true;
    fighter.Update();
    fighter.Update();
    allow_stage_track_play = false;
    assert(stage_track_play_calls == 1 && stage_track_path == "data/bgm/st99.ogg");
    assert(fighter.fantasy_hits == 7 && fighter.action == 300);
    fighter.SetAction(Character::kIdle);
    const short remaining = fighter.fantasy_time;
    fighter.Update();
    assert(fighter.action == 669 && fighter.fantasy_time == remaining);
    fighter.hit_stop = 0;
    fighter.objects->ClearObjects();
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(!fighter.fantasy_time && !fighter.fantasy_hits && !fighter.fantasy_hit_locked);
    assert(fighter.pending_time_stop == 70);

    fighter.SetSequence(1);
    fighter.sequence_time = 180;
    fighter.Update();
    assert(fighter.objects->Active().size() == 8);
    assert(fighter.objects->Active().front()->parameters[2] == 3);
    assert(fighter.objects->Active().back()->parameters[2] == 5);
    fighter.sequence_time = 182;
    fighter.Update();
    assert(fighter.objects->Active().size() == 8);
    fighter.sequence_time = 240;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.gravity.y == 0.2f);

    PrepareReimu(fighter, target);
    fighter.SetAction(300);
    fighter.fantasy_hits = 6;
    fighter.fantasy_time = 20;
    fighter.collision = AttackObject::kHitContact;
    target.time_stop = 1;
    fighter.Update();
    assert(fighter.fantasy_hits == 7 && fighter.fantasy_time == 19);
    assert(stage_track_play_calls == 1);
    target.hp = 0;
    fighter.Update();
    assert(fighter.fantasy_time == -1);
}

void CheckReimuSpells(Reimu& fighter, Reimu& target) {
    const short ids[] = {600, 650};
    for (int i = 0; i < 2; ++i) {
        PrepareReimu(fighter, target);
        fighter.SetAction(ids[i]);
        fighter.SetSequence(1);
        fighter.sequence_time = 5;
        fighter.action_data[0] = 1;
        fighter.Update();
        assert(fighter.action_data[0] == 2 && fighter.objects->Active().size() == 2);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(first.action == 850 && last.action == 850);
        assert(first.parameters[0] == -195 && last.parameters[0] == 195);
        assert(first.parameters[1] == 15 && last.parameters[2] == 4);
        if (i == 0) {
            assert(first.position.x < 400 && first.position.y < 120);
            assert(last.position.x < 400 && last.position.y > 120);
        } else {
            assert(first.position.x == 418 && first.position.y == 120);
            assert(last.position.x == 418 && last.position.y == 120);
        }
        fighter.sequence_time = 31;
        fighter.Update();
        assert(fighter.sequence == (i == 0 ? 2 : 1));
    }

    PrepareReimu(fighter, target);
    fighter.SetAction(607);
    fighter.SetSequence(1);
    fighter.sequence_time = 70;
    fighter.action_values[0] = 14;
    fighter.Update();
    assert(fighter.objects->Active().size() == 4 && fighter.action_values[0] == 15);
    assert(fighter.objects->Active().front()->parameters[0] == 350);
    assert(fighter.objects->Active().back()->parameters[0] == 620);
    assert(fighter.objects->Active().back()->parameters[1] == 220);
    fighter.sequence_time = 75;
    fighter.Update();
    assert(fighter.objects->Active().size() == 4);
}

void CheckReimuStory(Reimu& fighter, Reimu& target) {
    const int delays[] = {30, 30, 20, 10};
    const int counts[] = {3, 4, 6, 8};
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        PrepareReimu(fighter, target);
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[0] == delays[difficulty]);
        fighter.sequence_time = delays[difficulty] - 1;
        fighter.Update();
        assert(fighter.sequence == 2);
        BeforeNextFrame(fighter, 2);
        SeedRandom(11);
        fighter.Update();
        assert(fighter.objects->Active().size() == counts[difficulty]);
        const CharacterObject& first = *fighter.objects->Active().front();
        assert(first.action == 900 && first.parameters[0] == fighter.action_values[1]);
        assert(first.parameters[1] >= 7.5f && first.parameters[3] >= 20);

        PrepareReimu(fighter, target);
        fighter.SetAction(720);
        BeforeNextSequence(fighter, 1);
        SeedRandom(37);
        fighter.Update();
        const int seals = 6 + difficulty * 2;
        assert(fighter.action_data[0] == (difficulty < 2 ? 480 : 420));
        assert(fighter.objects->Active().size() == seals);
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
             it != fighter.objects->Active().end(); ++it, ++i) {
            assert((*it)->action == 910);
            assert((*it)->parameters[0] == 360.0f / seals * i);
            assert((*it)->parameters[2] == i % 3 + 3);
            assert((*it)->parameters[3] == i % (seals / 2) * 480.0f / seals);
        }

        PrepareReimu(fighter, target);
        fighter.SetAction(740);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const CharacterObject& barrier = *fighter.objects->Active().front();
        assert(barrier.action == 930 + difficulty);
        assert(fighter.sequence == (difficulty ? 2 : 1));
        assert(fighter.counters[2] == (difficulty ? 480 : 0));
    }

    // The two alternating patterns share a parameter buffer only when the
    // four directional shots precede the sparks.
    g_Difficulty = 1;
    for (int alternate = 0; alternate <= 1; ++alternate) {
        PrepareReimu(fighter, target);
        fighter.SetAction(730);
        fighter.counters[5] = alternate;
        fighter.action_data[2] = 240;
        fighter.action_values[0] = 175;
        fighter.action_values[1] = 2;
        fighter.action_values[2] = 15;
        fighter.action_values[3] = 2;
        BeforeNextSequence(fighter, 4);
        SeedRandom(17);
        fighter.Update();
        assert(fighter.counters[5] != alternate);
        assert(fighter.objects->Active().size() == 6);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& last = *fighter.objects->Active().back();
        if (alternate) {
            assert(first.action == 922 && last.action == 920 && last.parameters[3] == 240);
#ifndef TH123_MATCH_RETAIL_LAYOUT
            assert(first.parameters[3] == 0);
#endif
        } else {
            assert(first.action == 920 && last.action == 922 && last.parameters[3] == 240);
        }
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int difficulty = -1; difficulty <= 4; difficulty += 5) {
        g_Difficulty = difficulty;
        PrepareReimu(fighter, target);
        fighter.SetAction(720);
        fighter.action_values[0] = 1;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.objects->Active().empty());
    }
#endif
}

void TestReimuUpdate() {
    const int saved_difficulty = g_Difficulty;
    const int saved_weather = g_WeatherId;
    const Camera saved_camera = g_Camera;
    BackgroundManager* const saved_background = g_BackgroundManager;
    BackgroundManager background;
    g_BackgroundManager = &background;
    g_WeatherId = 0;
    EffectTrace effects;
    Setup setup(kReimu);
    Reimu fighter(&setup);
    Reimu target(&setup);
    Prepare(target);
    CheckReimuMovement(fighter, target);
    CheckReimuAmulets(fighter, target);
    CheckReimuFans(fighter, target);
    CheckReimuKicks(fighter, target);
    CheckReimuSpells(fighter, target);
    CheckReimuFantasyNature(fighter, target);
    CheckReimuStory(fighter, target);
    g_BackgroundManager = saved_background;
    g_Camera = saved_camera;
    g_WeatherId = saved_weather;
    g_Difficulty = saved_difficulty;
}

} // namespace
