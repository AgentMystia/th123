#pragma once

namespace {

void PrepareIku(Iku& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(8, 0);
    fighter.objects->ClearObjects();
    fighter.hp = 8000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_scale = 1;
    fighter.recharge_delay = 0;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.weather = -1;
}

void TestIkuTimers() {
    Setup setup(kIku);
    Iku fighter(&setup);
    Iku target(&setup);
    PrepareIku(fighter);
    PrepareIku(target);
    fighter.opponent = &target;
    fighter.hit_stop = 1;
    fighter.render_mode = kNormal;
    fighter.counter_tint_angle = 0;
    fighter.evasion_time = 2;
    fighter.counter_time = 2;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 117 && fighter.frame_time == 0);
    assert(fighter.evasion_time == 1 && fighter.counter_time == 1);
    assert(fighter.render_mode == kColor && fighter.counter_tint_angle == 8);
    fighter.Update();
    assert(!fighter.evasion_time && !fighter.counter_time);
    assert(fighter.render_mode == kColor && fighter.counter_tint_angle == 16);
    fighter.Update();
    assert(fighter.render_mode == kNormal && !fighter.frame_time);

    // Other palette effects suppress the counter tint, even on its last tick.
    fighter.counter_time = 3;
    fighter.render_mode = kGrayscale;
    fighter.Update();
    assert(fighter.render_mode == kGrayscale && fighter.counter_tint_angle == 16);
    fighter.render_mode = kNormal;
    fighter.yellow_tint_time = 1;
    fighter.Update();
    assert(fighter.render_mode == kNormal && fighter.counter_tint_angle == 16);
    fighter.yellow_tint_time = 0;
    fighter.rainbow_time = 1;
    fighter.Update();
    assert(!fighter.counter_time && fighter.counter_tint_angle == 16);
    fighter.rainbow_time = 0;

    // At exactly zero HP each spell tests a different side of the match.
    fighter.hp = 0;
    fighter.evasion_time = fighter.counter_time = 5;
    fighter.Update();
    assert(!fighter.evasion_time && fighter.counter_time == 4);
    fighter.hp = 8000;
    fighter.hit_stop = 0;
    target.hp = 0;
    target.time_stop = 1;
    fighter.evasion_time = fighter.counter_time = 5;
    fighter.Update();
    assert(fighter.evasion_time == 4 && !fighter.counter_time && !fighter.frame_time);
    target.hp = -1;
    fighter.Update();
    assert(!fighter.evasion_time && !fighter.frame_time);
    fighter.evasion_time = fighter.counter_time = 9;
    fighter.entrance_tint = 32;
    fighter.background_y = 300;
    fighter.ResetRound();
    assert(!fighter.evasion_time && !fighter.counter_time);
    assert(!fighter.entrance_tint && fighter.background_y == 0);
}

void TestIkuGuards() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    fighter.hit_stop = 1;
    fighter.direction = -1;
    const int actions[] = {150, 154, 158};
    const int x[] = {569, 582, 597};
    const int y[] = {137, 87, 136};
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(actions[i]);
        fighter.guard_effect_active = 0;
        fighter.Update();
        fighter.Update();
        assert(fighter.objects->Active().size() == static_cast<unsigned>(i + 1));
        const CharacterObject& guard = *fighter.objects->Active().back();
        assert(fighter.guard_effect_active && guard.action == 998);
        assert(guard.position.x == x[i] && guard.position.y == y[i]);
    }
}

void TestIkuFlightPoses() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    EffectTrace effects;
    const short angles[] = {-135, -134, -46, -45, 0, 45, 46, 134, 135};
    const short poses[] = {6, 4, 4, 1, 1, 1, 4, 4, 6};
    for (int i = 0; i < 9; ++i) {
        fighter.SetAction(Character::kFlight);
        fighter.position.y = 100;
        fighter.action_values[1] = angles[i];
        fighter.action_data[1] = angles[i];
        fighter.input.buttons[3] = 1;
        fighter.evasion_time = 6;
        fighter.strike_immunity = 0;
        fighter.spirit = 1000;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == poses[i] && fighter.evasion_time == 5);
        // Entering 4 or 6 returns before steering and spending spirit.
        if (poses[i] == 1) {
            assert(fighter.spirit == 992 && fighter.strike_immunity == 2);
        } else {
            assert(fighter.spirit == 1000 && !fighter.strike_immunity);
        }
    }

    fighter.SetAction(Character::kFlight);
    fighter.position.y = 700;
    fighter.SetSequence(4);
    fighter.weather = Character::kFreeGuardEscape;
    fighter.action_values[1] = 85;
    fighter.action_data[1] = 90;
    fighter.spirit = 1000;
    fighter.Update();
    assert(fighter.action_values[1] == 88 && fighter.action_data[2] == 5);
    assert(fighter.spirit == 996 && !fighter.speed.y);
    fighter.position.y = 250;
    fighter.action_values[1] = 182;
    fighter.action_data[1] = 180;
    fighter.Update();
    assert(fighter.action_values[1] == -181 && fighter.action_data[2] == -2);
    assert(fighter.sequence == 6);
}

void TestIkuFlightRecovery() {
    Setup setup(kIku);
    Iku fighter(&setup);
    Iku target(&setup);
    PrepareIku(fighter);
    PrepareIku(target);
    fighter.opponent = &target;
    const int pose[] = {3, 8};
    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(Character::kFlight);
        fighter.SetSequence(pose[i]);
        fighter.SetFrame(6);
        fighter.direction = i ? -1 : 1;
        fighter.position.y = 300;
        target.position.x = i ? 800 : 400;
        fighter.action_values[1] = 0;
        fighter.action_data[1] = 0;
        fighter.action_data[3] = 9;
        fighter.input.buttons[3] = 0;
        fighter.Update();
        assert(fighter.sequence == pose[i] && fighter.speed.x == 10);
        fighter.Update();
        assert(fighter.sequence == (i ? 11 : 9) && fighter.action_data[0] == 6);
        assert(fighter.frame == 6 && fighter.frame_time == 0);
        assert(fighter.direction == (i ? 1 : -1) && fighter.speed.x == -10);
    }
}

void TestIkuFanShot() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    EffectTrace effects;
    for (int action = 400; action <= 406; ++action) {
        if (action == 403 || action == 405) {
            continue;
        }
        for (int charged = 0; charged <= 1; ++charged) {
            fighter.objects->ClearObjects();
            fighter.position.y = action >= 404 ? 100.0f : 0.0f;
            fighter.card_gauge = 0;
            fighter.spirit = 1000;
            fighter.input.buttons[1] = charged;
            fighter.SetAction(action);
            BeforeNextFrame(fighter, 4);
            fighter.Update();
            assert(fighter.sequence == charged && fighter.objects->Active().empty());
            BeforeNextFrame(fighter, charged ? 4 : 7);
            fighter.Update();
            assert(fighter.card_gauge == (charged ? 50 : 30) && fighter.spirit == 800);
            assert(fighter.recharge_delay == 45 && fighter.collision == AttackObject::kHitContact);
            const bool low = action == 402;
            const int first = low ? (charged ? 10 : 12) : (charged ? 60 : 40);
            const int step = low ? (charged ? 10 : 12) : (charged ? 15 : 20);
            const int count = low ? (charged ? 5 : 3) : (charged ? 9 : 5);
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            assert(shots.size() == static_cast<unsigned>(count));
            int index = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++index) {
                const CharacterObject& shot = **it;
                assert(shot.action == 800 && shot.parameters[0] == first - index * step);
                assert(shot.parameters[1] == 8 && !shot.parameters[2]);
                assert(shot.position.x == (low ? 695 : action >= 404 ? 692 : 700));
                assert(shot.position.y == (low ? 85 : action >= 404 ? 250 : 132));
            }
        }
    }
}

void TestIkuLandingAndLightning() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    fighter.SetAction(418);
    fighter.SetSequence(2);
    fighter.speed.y = -1;
    fighter.gravity.y = 0.5f;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.frame_time && !fighter.sequence_time);
    assert(!fighter.speed.x && !fighter.speed.y);
    for (int action = 545; action <= 546; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        BeforeNextFrame(fighter, 12);
        fighter.Update();
        const std::list<CharacterObject*>& bolts = fighter.objects->Active();
        assert(bolts.size() == 2);
        assert(bolts.front()->action == 817 && bolts.back()->action == 817);
        assert(bolts.front()->parameters[1] == action - 545);
        assert(bolts.back()->parameters[1] == action - 545);
        assert(!bolts.front()->parameters[2] && bolts.back()->parameters[2] == 5);
    }
}

void TestIkuVolley() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    EffectTrace effects;
    const float angle[] = {-30, -15, -20, -10, -10, -5, -5, -2.5f};
    for (int action = 565; action <= 568; ++action) {
        for (int charged = 0; charged <= 1; ++charged) {
            fighter.objects->ClearObjects();
            fighter.position.y = action >= 567 ? 200.0f : 0.0f;
            fighter.speed.y = 0;
            fighter.spirit = 1000;
            fighter.card_gauge = 0;
            fighter.input.buttons[action == 565 || action == 567 ? 1 : 2] = charged;
            fighter.SetAction(action);
            BeforeNextFrame(fighter, 5);
            fighter.Update();
            assert(fighter.sequence == charged && !fighter.action_data[0]);
            BeforeNextFrame(fighter, charged ? 2 : 6);
            fighter.Update();
            assert(fighter.action_data[0] && fighter.spirit == 800 && fighter.card_gauge == 50);
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            assert(shots.empty());
            const int limit = charged ? 4 : 3;
            for (int tick = 0; tick < 25; ++tick) {
                fighter.Update();
                const int pairs = tick / 6 + 1;
                assert(fighter.action_data[2] == (pairs < limit ? pairs : limit));
                assert(shots.size() == static_cast<unsigned>(2 * fighter.action_data[2]));
            }
            int index = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++index) {
                const CharacterObject& shot = **it;
                assert(shot.action == 818 && shot.parameters[0] == angle[index]);
                assert(shot.parameters[1] == (index / 2 + 1) * 10 && !shot.parameters[2]);
                assert(shot.position.x == 739 && shot.position.y == fighter.position.y + 145);
            }
        }
    }
}

void TestIkuSpellActivation() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    EffectTrace effects;

    fighter.SetAction(607);
    BeforeNextSequence(fighter, 16);
    fighter.Update();
    assert(fighter.action == Character::kIdle && fighter.evasion_time == 900);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 857);
    fighter.objects->ClearObjects();
    fighter.SetAction(608);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.counter_time == 600 && fighter.evasion_time == 899);
    assert(fighter.objects->Active().size() == 13);
    const CharacterObject& aura = *fighter.objects->Active().front();
    assert(aura.action == 858 && aura.parameters[1] == 0.25f && !aura.parameters[2]);
    const CharacterObject& spark = *fighter.objects->Active().back();
    assert(spark.action == 815 && spark.parameters[1] == 12 && spark.parameters[2] == 2);
    fighter.objects->ClearObjects();
    fighter.position.y = 180;
    BeforeNextSequence(fighter, 5);
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.action_values[0] == 14);
    assert(fighter.speed.x == 4.5f && fighter.speed.y == 15 && !fighter.gravity.y);
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kHitContact;
    fighter.action_data[0] = 3;
    fighter.sequence_time = 14;
    fighter.Update();
    assert(fighter.collision == AttackObject::kNoContact && !fighter.action_data[0]);
    assert(fighter.sequence == 6 && fighter.gravity.y == 0.6f);
    g_BackgroundManager = 0;
}

void TestIkuAlternatingStorm() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    for (int action = 610; action <= 660; action += 50) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.position.y = action == 610 ? 0.0f : 75.0f;
        // One complete synthetic loop takes 80 ticks. Stay in the firing sequence.
        fighter.pattern->loop = true;
        CharacterPatternData* firing = fighter.pattern;
        const std::list<CharacterObject*>& waves = fighter.objects->Active();
        for (int tick = 0; tick <= 120; ++tick) {
            fighter.Update();
            if (tick % 10 == 0) {
                assert(waves.size() == 3);
                const CharacterObject& first = *waves.front();
                const CharacterObject& last = *waves.back();
                assert(first.action == 860 && first.position.y == fighter.position.y + 275);
                assert(first.direction == (tick % 20 ? -1 : 1));
                assert(first.parameters[1] == 12 && first.parameters[2] == 0);
                assert(last.direction == -1 && last.parameters[0] == first.parameters[0]);
                assert(last.parameters[2] == 6);
                fighter.objects->ClearObjects();
            } else {
                assert(waves.empty());
            }
        }
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        firing->loop = false;
    }
    g_BackgroundManager = 0;
}

void TestIkuStoryRings() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    const int old_difficulty = g_Difficulty;
    for (int level = 0; level <= 3; ++level) {
        g_Difficulty = level;
        fighter.objects->ClearObjects();
        fighter.SetAction(730);
        BeforeNextSequence(fighter, 5);
        fighter.position.y = 230;
        fighter.Update();
        assert(fighter.sequence == 5 && !fighter.sequence_time);
        const std::list<CharacterObject*>& ring = fighter.objects->Active();
        assert(ring.size() == static_cast<size_t>(2 + level * 12));
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = ring.begin();
             it != ring.end(); ++it, ++i) {
            const CharacterObject& shot = **it;
            assert(shot.action == 920 && shot.position.y == 330);
            if (i < 2) {
                assert(shot.parameters[2] == i + 1 && shot.layer == -1);
            } else {
                const int wave = (i - 2) / 12;
                assert(shot.parameters[0] == (i - 2) % 12 * 30 + wave * 10);
                assert(shot.parameters[1] == 6 - 2 * wave && shot.parameters[2] == 7);
            }
        }
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 6 && !fighter.sequence_time);
    }
    g_Difficulty = old_difficulty;
}

void TestIkuStoryRecovery() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    fighter.SetAction(740);
    BeforeNextSequence(fighter, 1);
    fighter.position.x = 760;
    fighter.Update();
    // This action advances once before initializing movement and once after.
    assert(fighter.sequence == 1 && fighter.sequence_time == 1 && fighter.frame_time == 1);
    assert(fighter.direction == -1 && fighter.speed.x == 2);
    assert(fighter.speed.y == 10 && fighter.gravity.y == 0.25f);
    fighter.Update();
    assert(fighter.sequence_time == 3 && fighter.frame_time == 3 && fighter.speed.y == 9.75f);
    assert(fighter.strike_immunity == 2 && fighter.projectile_immunity == 2);
    BeforeNextSequence(fighter, 5);
    fighter.action_data[0] = 10;
    fighter.action_data[2] = 30;
    fighter.Update();
    assert(!fighter.action_data[0] && !fighter.action_data[2]);
    assert(fighter.sequence == 5 && fighter.sequence_time == 1 && fighter.frame_time == 1);
}

void TestIkuEntrance() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Camera saved = g_Camera;
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    fighter.SetAction(781);
    fighter.entrance_tint = 254;
    fighter.Update();
    assert(fighter.entrance_tint == 255 && fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 995);
    fighter.SetSequence(1);
    fighter.action_data[1] = 0;
    fighter.action_values[0] = -3;
    fighter.action_values[1] = 6;
    fighter.Update();
    assert(g_Camera.lock_x && g_Camera.lock_y && g_Camera.lock_scale);
    assert(g_Camera.fixed_position.x == 640 && g_Camera.fixed_position.y == 0);
    assert(g_Camera.fixed_scale == 1 && fighter.entrance_tint == 255);
    assert(fighter.background_y == 3 && background.offset.y == 3);
    fighter.Update();
    assert(fighter.action == Character::kStoryIdle && !fighter.background_y);
    assert(background.offset.y == 0);
    g_Camera = saved;
    g_BackgroundManager = 0;
}

void TestIkuElectricThrow() {
    TestBattle battle;
    g_BattleManager = &battle;
    Setup setup(kIku);
    Iku fighter(&setup);
    Iku target(&setup);
    PrepareIku(fighter);
    PrepareIku(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.skill_levels[9] = 4;
    fighter.weather = Character::kFastRecharge;
    impact.attacker = &fighter;
    impact.target = &target;
    for (short action = 530; action <= 531; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        assert(fighter.sequence == 4);
        // Capture uses the first frame of the destination sequence.
        fighter.SetSequence(action == 530 ? 5 : 1);
        CharacterFrameData& hold = *fighter.attack_frame;
        const int old_x = hold.effect_x;
        const int old_y = hold.effect_y;
        const short old_action = hold.unknown_a0[2];
        hold.effect_x = 32;
        hold.effect_y = -90;
        hold.unknown_a0[2] = 100;
        fighter.SetSequence(4);
        fighter.collision = AttackObject::kHitContact;
        fighter.Update();
        assert(fighter.sequence == (action == 530 ? 5 : 1));
        assert(target.action == 100 && !target.clamp_horizontal && target.direction == -1);
        assert(target.position.x == 672 && target.position.y == 90);
        const CharacterObject& arc = *fighter.objects->Active().back();
        assert(arc.action == 821 && arc.position.y == 15 && arc.parameters[2] == 3);
        hold.effect_x = old_x;
        hold.effect_y = old_y;
        hold.unknown_a0[2] = old_action;

        impact.hits = 0;
        fighter.SetSequence(2);
        fighter.sequence_time = 28;
        fighter.Update();
        assert(!impact.hits);
        fighter.Update();
        assert(impact.hits == 1 && impact.base_damage == 150 && impact.rate == 990);
        fighter.sequence_time = 79;
        fighter.Update();
        assert(impact.hits == 2 && impact.scale);
        fighter.sequence_time = 84;
        fighter.Update();
        assert(impact.hits == 2);
        fighter.sequence_time = 99;
        fighter.Update();
        assert(fighter.sequence == 3);
        BeforeNextFrame(fighter, 1);
        const size_t before = fighter.objects->Active().size();
        fighter.Update();
        assert(impact.hits == 3 && impact.rate == 850 && impact.scale);
        assert(impact.base_damage == (action == 530 ? 1350 : 900));
        assert(fighter.objects->Active().size() == before + 12);
        assert(target.action == 73 && target.clamp_horizontal);
        assert(target.knockback.x == 24 && target.knockback.y == -24);
        assert(target.recovery_delay == 6000 && target.limit == 100);
    }
    fighter.opponent = &fighter;
    target.opponent = &target;
    g_BattleManager = 0;
}

void TestIkuField() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    const int duration[] = {90, 90, 110, 140, 180};
    const float speed[] = {0.25f, 0.25f, 0.3f, 0.3f, 0.35f};
    for (short action = 550; action <= 551; ++action) {
        for (char level = 0; level <= 4; ++level) {
            fighter.objects->ClearObjects();
            fighter.skill_levels[10] = level;
            fighter.spirit = 1000;
            fighter.card_gauge = 0;
            fighter.SetAction(action);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.skill_index == 10 && fighter.spirit == 800 && fighter.card_gauge == 50);
            assert(fighter.objects->Active().size() == 2);
            const CharacterObject& flash = *fighter.objects->Active().front();
            const CharacterObject& field = *fighter.objects->Active().back();
            assert(flash.action == 822 && flash.parameters[2] == 2);
            assert(field.action == 822 && field.parameters[2] == 1);
            assert(field.parameters[1] == speed[level] && !field.parameters[3]);

            const int end = action == 550 ? 60 : duration[level];
            fighter.sequence_time = end - 2;
            fighter.Update();
            assert(fighter.sequence == 1 && fighter.sequence_time == end - 1);
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.sequence_time);
            assert(fighter.objects->Active().size() == 2 && fighter.spirit == 800);
        }
    }
}

void TestIkuAirRush() {
    Setup setup(kIku);
    Iku fighter(&setup);
    PrepareIku(fighter);
    fighter.SetAction(310);
    fighter.SetSequence(1);
    fighter.position.y = 100;
    fighter.collision = AttackObject::kHitContact;
    fighter.action_data[0] = 3;
    fighter.Update();
    assert(fighter.speed.x == 15 && fighter.action_data[0] == 5);
    fighter.Update();
    assert(fighter.collision == AttackObject::kNoContact && !fighter.action_data[0]);
    fighter.sequence_time = 30;
    fighter.Update();
    assert(fighter.sequence == 1);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == 7.5f && fighter.speed.y == 5.5f);
    // Crossing the floor while moving up does not end this rush.
    fighter.position.y = -4;
    fighter.speed.y = 2;
    fighter.Update();
    assert(fighter.action == 310 && fighter.speed.y == 1.5f);
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.action == Character::kFalling && !fighter.position.y && !fighter.speed.y);
}

void TestIkuUpdate() {
    TestIkuTimers();
    TestIkuGuards();
    TestIkuFlightPoses();
    TestIkuFlightRecovery();
    TestIkuFanShot();
    TestIkuLandingAndLightning();
    TestIkuVolley();
    TestIkuSpellActivation();
    TestIkuAlternatingStorm();
    TestIkuStoryRings();
    TestIkuStoryRecovery();
    TestIkuEntrance();
    TestIkuElectricThrow();
    TestIkuField();
    TestIkuAirRush();
}

} // namespace
