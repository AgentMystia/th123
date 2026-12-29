#pragma once

namespace {

void PrepareSakuya(Sakuya& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(8, 0);
    fighter.objects->ClearObjects();
    fighter.hp = 8000;
    fighter.spirit = fighter.max_spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_scale = 1;
    fighter.recharge_delay = 0;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.weather = Character::kNoWeather;
    fighter.hit_stop = fighter.time_stop = fighter.pending_time_stop = 0;
}

void TestSakuyaSlowTime() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(fighter);
    PrepareSakuya(opponent);
    fighter.opponent = &opponent;
    fighter.hit_stop = 1;
    fighter.slow_time = 3;
    opponent.render_mode = kGrayscale;
    fighter.Update();
    assert(fighter.slow_time == 2 && !fighter.pending_time_stop);
    assert(!fighter.card_gain_scale && opponent.render_mode == kNormal && !fighter.frame_time);
    fighter.Update();
    assert(fighter.slow_time == 1 && fighter.pending_time_stop == 1);
    fighter.pending_time_stop = 0;
    fighter.Update();
    assert(!fighter.slow_time && !fighter.pending_time_stop);
    fighter.SetAction(601);
    fighter.SetSequence(4);
    fighter.hit_stop = 1;
    fighter.slow_time = 3;
    fighter.Update();
    assert(fighter.slow_time == 2 && !fighter.pending_time_stop);
    fighter.SetSequence(3);
    fighter.Update();
    // Cancellation clears the clock before its even-tick check and decrement.
    assert(fighter.slow_time == -1 && fighter.pending_time_stop == 1);
}

void TestSakuyaFreezeTime() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(fighter);
    PrepareSakuya(opponent);
    fighter.opponent = &opponent;
    opponent.time_stop = 1;
    fighter.spirit = 50;
    fighter.freeze_time = 2;
    fighter.rate_bonus_time = 3;
    fighter.Update();
    assert(fighter.freeze_time == 1 && fighter.rate_bonus_time == 2 && !fighter.frame_time);
    assert(!fighter.limit_scale && fighter.rate_scale == 0.25f);
    assert(fighter.pending_time_stop == 2 && !fighter.card_gain_scale && fighter.spirit == 1000);
    assert(fighter.strike_immunity == 2 && fighter.projectile_immunity == 2);
    assert(opponent.render_mode == kGrayscale);
    fighter.Update();
    assert(!fighter.freeze_time && opponent.render_mode == kNormal);
    fighter.opponent_freeze_time = 3;
    fighter.Update();
    assert(opponent.hit_stop == 2 && fighter.opponent_freeze_time == 2);
    assert(opponent.render_mode == kGrayscale && !fighter.rate_bonus_time);
    opponent.hp = 0;
    fighter.rate_bonus_time = 7;
    fighter.Update();
    assert(!fighter.opponent_freeze_time && !fighter.rate_bonus_time);
    assert(opponent.render_mode == kNormal);
}

void TestSakuyaOverlappingClocks() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(fighter);
    PrepareSakuya(opponent);
    fighter.opponent = &opponent;
    fighter.hit_stop = 2;
    fighter.slow_time = 11;
    fighter.freeze_time = 10;
    fighter.opponent_freeze_time = 13;
    fighter.Update();
    assert(fighter.slow_time == -1 && !fighter.freeze_time && !fighter.opponent_freeze_time);
    assert(fighter.pending_time_stop == 2 && opponent.hit_stop == 2);
    assert(opponent.render_mode == kNormal && !fighter.frame_time);
    fighter.orbit_count = 4;
    fighter.release_orbit = true;
    fighter.ResetRound();
    assert(!fighter.slow_time && !fighter.freeze_time && !fighter.opponent_freeze_time);
    assert(!fighter.orbit_count && !fighter.release_orbit);
}

void TestSakuyaRollingStrike() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    PrepareSakuya(fighter);
    fighter.position.y = 200;
    fighter.SetAction(310);
    fighter.SetSequence(1);
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(fighter.action_data[0] == 2 && fighter.speed.x == 15);
    fighter.Update();
    assert(fighter.action_data[0] == 4 && fighter.collision == AttackObject::kHitContact);
    fighter.Update();
    assert(fighter.collision == AttackObject::kNoContact && !fighter.action_data[0]);
    fighter.sequence_time = 30;
    fighter.Update();
    assert(fighter.sequence == 1);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == 7.5f && fighter.speed.y == 5.5f);
    fighter.position.y = -1;
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.action == Character::kFalling && !fighter.position.y && !fighter.speed.y);
}

void TestSakuyaJump() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    PrepareSakuya(fighter);
    EffectTrace effects;
    fighter.SetAction(Character::kJumpForward);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 5 && fighter.speed.y == 15 && fighter.gravity.y == 0.7f);
    fighter.position.y = 200;
    fighter.SetAction(Character::kFalling);
    fighter.gravity.y = 0;
    fighter.speed.y = -0.5f;
    fighter.Update();
    assert(fighter.gravity.y == 0.6f && fighter.speed.y == -1.1f);
    fighter.position.y = 0;
    fighter.Update();
    assert(fighter.action == Character::kLand && !fighter.speed.x && !fighter.speed.y);
}

void TestSakuyaSweepLanding() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    const int first[] = {1, 2, 5, 6};
    for (int i = 0; i < 4; ++i) {
        PrepareSakuya(fighter);
        fighter.SetAction(304);
        fighter.SetSequence(first[i]);
        fighter.speed.x = 4;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.sequence == (i < 2 ? 3 : 7));
        assert(!fighter.speed.x && !fighter.speed.y && !fighter.position.y);
    }
}

void TestSakuyaFanAngles() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    opponent.position.x = 740;
    opponent.position.y = 750;
    const int actions[] = {400, 401, 404, 405, 406};
    const int angles[] = {-20, -40, -20, -10, 40};
    for (int i = 0; i < 5; ++i) {
        PrepareSakuya(fighter);
        fighter.opponent = &opponent;
        const bool air = i >= 2;
        fighter.position.y = air ? 250.0f : 0.0f;
        fighter.SetAction(actions[i]);
        fighter.input.buttons[1] = 0;
        BeforeNextFrame(fighter, air ? 5 : 6);
        fighter.Update();
        assert(!fighter.charging && fighter.action_values[2] == angles[i]);
        assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
        if (air) {
            assert(fighter.speed.x == -6 && fighter.speed.y == 9 && fighter.gravity.y == 0.7f);
        }
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.empty());
        fighter.Update();
        assert(shots.size() == 3 && fighter.card_gauge == 10);
        assert(fighter.collision == AttackObject::kHitContact);
        assert(shots.front()->action == 800 && shots.front()->parameters[1] == 5);
        assert(shots.front()->parameters[0] == angles[i] + (air ? -1 : -9));
        assert(shots.back()->parameters[0] == angles[i] + (air ? 9 : 1));
        fighter.Update();
        fighter.Update();
        assert(shots.size() == 3);
        fighter.Update();
        assert(shots.size() == 6 && fighter.card_gauge == 20);
        assert(shots.back()->parameters[0] == angles[i] + (air ? 7 : 3));
    }
}

void TestSakuyaChargedFan() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    for (int action = 404; action <= 406; ++action) {
        PrepareSakuya(fighter);
        fighter.position.y = 200;
        fighter.input.buttons[1] = 1;
        fighter.SetAction(action);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.spirit == 1000);
        effects.Check(fighter, 62, 670, 330, 1);
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.action_data[0] == 1 && fighter.spirit == 800);
        assert(fighter.speed.x == (action == 406 ? -4 : -6));
        assert(fighter.speed.y == (action == 406 ? 12 : 9));
        for (int i = 0; i < 21; ++i) {
            fighter.Update();
        }
        assert(fighter.objects->Active().size() == (action == 405 ? 15u : 21u));
        fighter.speed.y = -2;
        fighter.position.y = -1;
        fighter.air_moves = 2;
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.air_moves && !fighter.position.y);
        assert(!fighter.speed.x && !fighter.speed.y);
    }
}

void TestSakuyaColumns() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    for (int air = 0; air <= 1; ++air) {
        for (int charged = 0; charged <= 1; ++charged) {
            PrepareSakuya(fighter);
            fighter.position.y = air ? 200.0f : 0.0f;
            fighter.SetAction(air ? 415 : 411);
            fighter.SetSequence(charged);
            BeforeNextFrame(fighter, air ? (charged ? 2 : 5) : 7);
            fighter.Update();
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            assert(shots.size() == (charged ? 7u : 5u));
            assert(fighter.spirit == 800 && fighter.card_gauge == 50);
            assert(!fighter.charging && fighter.recharge_delay == 60);
            const int center = charged ? 3 : 2;
            int i = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++i) {
                const CharacterObject& shot = **it;
                const int distance = i < center ? center - i : i - center;
                assert(shot.action == 801 && !shot.parameters[2]);
                assert(shot.parameters[0] == center - i);
                assert(shot.parameters[1] == (charged ? 35 - distance : 30 - 2 * distance));
                assert(shot.position.x == (air ? 720 : 717));
                assert(shot.position.y == (air ? 260 + 20 * i :
                                           charged ? 25 + 15 * i : 40 + 20 * i));
            }
        }
    }
}

void TestSakuyaDescendingVolley() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    for (int charged = 0; charged <= 1; ++charged) {
        PrepareSakuya(fighter);
        fighter.position.y = 200;
        fighter.SetAction(416);
        fighter.SetSequence(charged);
        BeforeNextFrame(fighter, charged ? 2 : 6);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == (charged ? 7u : 5u));
        assert(shots.front()->parameters[0] == 60 && shots.front()->parameters[1] == 26);
        assert(shots.back()->parameters[0] == (charged ? 48 : 52));
        assert(shots.back()->position.x == (charged ? 770 : 730));
        assert(shots.back()->position.y == (charged ? 266 : 254));
        assert(fighter.speed.x == -5 && fighter.speed.y == 10 && fighter.gravity.y == 0.5f);
    }
}

void TestSakuyaRingSkill() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    for (int action = 500; action <= 503; ++action) {
        PrepareSakuya(fighter);
        const bool air = action >= 502;
        fighter.position.y = air ? 250.0f : 0.0f;
        fighter.skill_levels[0] = 3;
        fighter.SetAction(action);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == 12 && fighter.spirit == 800 && fighter.card_gauge == 50);
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = shots.begin();
             it != shots.end(); ++it, ++i) {
            const CharacterObject& shot = **it;
            assert(shot.action == 810 && shot.parameters[0] == (i / 2) * 60);
            assert(shot.parameters[1] == (action == 501 ? 200 : 150));
            assert(shot.parameters[2] == 2 + i % 2);
        }
        if (!air) {
            assert(fighter.gravity.y == 0.9f);
            assert(fighter.action_values[0] == (action == 500 ? 22 : 30));
            effects.Check(fighter, 128, 840, 0, -1);
        } else {
            assert(fighter.gravity.y == 0.6f);
        }
        fighter.SetSequence(2);
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[0] = 6;
        fighter.Update();
        assert(fighter.collision == AttackObject::kHitContact && fighter.action_data[0] == 7);
        fighter.Update();
        assert(!fighter.collision && !fighter.action_data[0]);
        fighter.sequence_time = action == 503 ? 45 : action == 501 ? 35 : 25;
        fighter.position.y = 100;
        fighter.Update();
        assert(fighter.sequence == 3);
        fighter.position.y = 0;
        fighter.speed.y = -2;
        fighter.Update();
        assert(fighter.sequence == 5 && !fighter.speed.x && !fighter.speed.y);
    }
}

void TestSakuyaOrbit() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    const int count[] = {4, 4, 5, 6, 8};
    for (int level = 0; level <= 4; ++level) {
        PrepareSakuya(fighter);
        fighter.skill_levels[8] = static_cast<char>(level);
        fighter.direction = -1;
        fighter.SetAction(510);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(fighter.orbit_count == count[level]);
        assert(static_cast<int>(shots.size()) == fighter.orbit_count);
        assert(fighter.collision == AttackObject::kHitContact && fighter.spirit == 800);
        effects.Check(fighter, 128, 440, 0, -1);
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = shots.begin();
             it != shots.end(); ++it, ++i) {
            const CharacterObject& shot = **it;
            assert(shot.action == 820 && shot.parameters[0] == 360 / count[level] * i);
            assert(shot.parameters[1] == 50 && !shot.parameters[2] && shot.parameters[3] == i + 1);
            assert(shot.position.x == 640 && shot.position.y == 100 && shot.direction == -1);
        }
        fighter.SetAction(511);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.spirit == 600 && fighter.card_gauge == 100);
        assert(fighter.orbit_count == count[level]);
    }
}

void TestSakuyaSpread() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    const int waves[] = {3, 4, 4, 4, 5};
    for (int level = 0; level <= 4; ++level) {
        for (int button = 1; button <= 2; ++button) {
            for (int charged = 0; charged <= 1; ++charged) {
                PrepareSakuya(fighter);
                fighter.skill_levels[1] = static_cast<char>(level);
                fighter.input.buttons[button] = charged;
                fighter.input.buttons[3 - button] = 1;
                fighter.SetAction(519 + button);
                BeforeNextFrame(fighter, 4);
                fighter.Update();
                assert(fighter.sequence == charged && fighter.spirit == 1000);
                if (charged) {
                    effects.Check(fighter, 62, 655, 90, 1);
                }
                BeforeNextFrame(fighter, charged ? 2 : 5);
                fighter.Update();
                assert(fighter.action_data[0] == 1 + charged && fighter.spirit == 800);
                assert(fighter.recharge_delay == 120 && fighter.card_gauge == 50);
                const std::list<CharacterObject*>& shots = fighter.objects->Active();
                assert(shots.empty());
                const int count = charged ? 4 : 3;
                for (int wave = 0; wave < waves[level]; ++wave) {
                    fighter.Update();
                    assert(static_cast<int>(shots.size()) == count * (wave + 1));
                    assert(shots.back()->action == 811 && shots.back()->parameters[1] == 14 - wave);
                    const int angle = button == 2 ? -140 + 5 * (count - 1) : charged ? -60 : -40;
                    assert(shots.back()->parameters[0] == angle - wave * 3);
                    fighter.Update();
                    assert(static_cast<int>(shots.size()) == count * (wave + 1));
                }
                fighter.Update();
                assert(static_cast<int>(shots.size()) == count * waves[level]);
                assert(fighter.action_values[0] == waves[level]);
            }
        }
    }
}

void TestSakuyaThrowKnife() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    const int actions[] = {525, 526, 530, 531};
    const int angles[] = {-45, -135, -90, -70};
    for (int i = 0; i < 4; ++i) {
        for (int charged = 0; charged <= 1; ++charged) {
            PrepareSakuya(fighter);
            fighter.input.buttons[1 + i % 2] = charged;
            fighter.SetAction(actions[i]);
            BeforeNextFrame(fighter, 4);
            fighter.Update();
            assert(fighter.sequence == charged);
            BeforeNextFrame(fighter, charged ? 2 : 5);
            fighter.Update();
            assert(fighter.objects->Active().size() == 1 && fighter.spirit == 800);
            const CharacterObject& shot = *fighter.objects->Active().front();
            assert(shot.action == (i < 2 ? 816 : 821));
            assert(shot.parameters[0] == angles[i] && shot.parameters[1] == (i == 3 ? 20 : 15));
            assert(shot.parameters[2] == (i < 2 ? 4 : 0) && shot.parameters[3] == charged);
            if (i >= 2) {
                assert(shot.position.x == 730 && shot.position.y == 160);
            }
        }
    }
}

void TestSakuyaKnifeVolleys() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    const int actions[] = {540, 541, 542, 543, 550, 551, 552, 553};
    for (int i = 0; i < 8; ++i) {
        const bool air = (i & 2) != 0;
        const bool wide = (i & 1) != 0;
        PrepareSakuya(fighter);
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.skill_levels[2] = 4;
        fighter.SetAction(actions[i]);
        // The latch reads B on the ground and C in the air for both spreads.
        fighter.charging = 1;
        fighter.input.buttons[1] = 0;
        fighter.input.buttons[2] = 1;
        BeforeNextFrame(fighter, air ? 5 : 7);
        fighter.Update();
        assert((fighter.charging != 0) == air);
        assert(fighter.collision == AttackObject::kHitContact && fighter.spirit == 800);
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        if (i < 4) {
            assert(shots.size() == 8 && shots.front()->action == 812);
            assert(shots.front()->parameters[0] == (wide ? 3 : 2));
            assert(shots.back()->parameters[0] == (wide ? -11 : -4));
            assert(shots.front()->parameters[1] == 39 && fighter.action_values[0] == 1.3f);
        } else {
            assert(shots.size() == 4 && shots.front()->action == 822);
            assert(shots.front()->parameters[0] == (wide ? 45 : 3));
            assert(shots.front()->parameters[1] == 25);
            assert(shots.front()->parameters[3] == (wide ? air ? -1.2f : -1.8f : 0.8f));
            assert(shots.back()->parameters[3] == -shots.front()->parameters[3]);
        }
        if (air) {
            BeforeNextFrame(fighter, 7);
            fighter.Update();
            assert(fighter.gravity.y == 0.5f);
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.Update();
            assert(fighter.sequence == 1 && !fighter.speed.y);
        }
    }
}

void TestSakuyaKnifeWall() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    for (int action = 545; action <= 548; ++action) {
        const bool air = action >= 547;
        const bool tilted = (action & 1) == 0;
        for (int level = 1; level <= 4; ++level) {
            PrepareSakuya(fighter);
            fighter.position.y = air ? 300.0f : 0.0f;
            fighter.skill_levels[6] = static_cast<char>(level);
            fighter.SetAction(action);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.spirit == 800 && fighter.recharge_delay == (level < 3 ? 120 : 60));
            if (air) {
                assert(fighter.speed.x == -10 && fighter.speed.y == 5 && fighter.gravity.y == 0.5f);
            }
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            const int rows = level + (tilted ? 3 : 2);
            assert(static_cast<int>(shots.size()) == 2 * rows - 1);
            int i = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++i) {
                const CharacterObject& shot = **it;
                assert(shot.action == 817 && shot.parameters[1] == 15 && !shot.parameters[2]);
                if (tilted) {
                    const int index = i < rows ? i : i - rows;
                    const int count = i < rows ? rows : rows - 1;
                    assert(shot.parameters[0] == 15 * (count - 1) - 30 * index);
                    if (level == 1 && i >= rows) {
                        // The second arc uses 30, 90 and 150 degrees.
                        const float x = index == 1 ? 710.0f : 650.0f;
                        assert(shot.position.x > x - 1 && shot.position.x < x + 1);
                        assert(shot.position.y == fighter.position.y + 60 + 40 * index);
                    }
                } else {
                    assert(!shot.parameters[0]);
                    if (i >= rows) {
                        assert(shot.position.x >= 690 && shot.position.x < 790);
                        assert(shot.position.y >= fighter.position.y &&
                               shot.position.y < fighter.position.y + 250);
                    }
                }
            }
        }
    }
}

void TestSakuyaVanish() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    for (int action = 560; action <= 563; ++action) {
        const bool air = action >= 562;
        PrepareSakuya(fighter);
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.skill_levels[3] = 4;
        fighter.SetAction(action);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(fighter.spirit == 800 && shots.size() == 6);
        assert(shots.front()->action == 813 && shots.front()->parameters[2] == 0);
        assert(shots.back()->parameters[2] == 5 && shots.back()->position.x == 632);
        fighter.sequence_time = 9;
        fighter.Update();
        assert(fighter.sequence == 1 && shots.size() == 6);
        fighter.Update();
        assert(fighter.sequence == 2 && shots.size() == 8);
        assert(shots.back()->position.x == (air ? 662 : 640));
        assert(shots.back()->position.y == (air ? 206 : 0));
        assert(shots.back()->parameters[0] == -10 && shots.back()->parameters[2] == 7);
        const int distance = air ? 350 : 450;
        assert(fighter.speed.x == (action & 1 ? -distance : distance));
        assert(fighter.speed.y == 15 && fighter.gravity.y == (air ? 0.5f : 0.25f));
        fighter.Update();
        assert(!fighter.speed.x && !fighter.speed.y);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(fighter.strike_immunity == 2 && shots.size() == 11);
        assert(shots.back()->parameters[2] == 10);
        fighter.position.y = 0;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.speed.y && !fighter.position.y);
    }
}

void TestSakuyaCounter() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    opponent.position.x = 380;
    for (int action = 565; action <= 568; ++action) {
        PrepareSakuya(fighter);
        fighter.opponent = &opponent;
        fighter.position.y = action >= 567 ? 200.0f : 0.0f;
        fighter.SetAction(action);
        fighter.collision = AttackObject::kParried;
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(fighter.pending_time_stop == 60 && fighter.sequence == 1);
        assert(shots.size() == 1 && shots.front()->parameters[2] == 2);
        BeforeNextSequence(fighter, 2);
        fighter.Update();
        assert(shots.size() == 41 && fighter.position.x == 530 && !fighter.position.y);
        int i = 0;
        std::list<CharacterObject*>::const_iterator it = shots.begin();
        for (++it; it != shots.end(); ++it, ++i) {
            assert((*it)->action == 818 && (*it)->parameters[1] == 20);
            assert((*it)->parameters[0] == (i < 20 ? 176 : 184) + (i % 20) * 18);
        }
        if (action >= 567) {
            BeforeNextSequence(fighter, 3);
            fighter.Update();
            assert(fighter.action == (action == 567 ? Character::kIdle : Character::kFalling));
        }
    }
}

void TestSakuyaClockDash() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    for (int action = 570; action <= 571; ++action) {
        for (int facing = -1; facing <= 1; facing += 2) {
            PrepareSakuya(fighter);
            fighter.opponent = &opponent;
            fighter.direction = static_cast<char>(facing);
            fighter.SetAction(action);
            const int sequence = action == 570 ? 1 : 3;
            fighter.SetSequence(sequence);
            opponent.position.x = static_cast<float>(640 + 201 * facing);
            fighter.Update();
            assert(fighter.sequence == sequence);
            opponent.position.x = static_cast<float>(640 - 100 * facing);
            fighter.Update();
            assert(fighter.sequence == sequence);
            opponent.position.x = static_cast<float>(640 + 200 * facing);
            fighter.Update();
            assert(fighter.sequence == sequence + 1 && !fighter.sequence_time);
            fighter.SetSequence(sequence);
            opponent.position.x = static_cast<float>(640 + 300 * facing);
            fighter.sequence_time = 15;
            fighter.Update();
            assert(fighter.sequence == sequence + 1);
        }
    }
}

void TestSakuyaTimeCards() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    PrepareSakuya(fighter);
    fighter.SetAction(601);
    BeforeNextSequence(fighter, 2);
    fighter.Update();
    effects.Check(fighter, 115, 666, 88, 1);
    assert(fighter.pending_time_stop == 40 && fighter.background_index == 5);
    BeforeNextSequence(fighter, 4);
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(fighter.slow_time == 300 && shots.size() == 1);
    assert(shots.front()->action == 851 && shots.front()->layer == -2);
    assert(shots.front()->position.x == 640 && shots.front()->position.y == 480);
    fighter.Update();
    assert(fighter.slow_time == 299 && fighter.pending_time_stop == 1);
    PrepareSakuya(fighter);
    fighter.SetAction(604);
    fighter.SetSequence(1);
    fighter.sequence_time = 60;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.pending_time_stop == 40);
    BeforeNextSequence(fighter, 4);
    fighter.Update();
    assert(fighter.freeze_time == 300 && fighter.rate_bonus_time == 300);
    assert(shots.size() == 1 && shots.front()->action == 854);
    fighter.Update();
    assert(fighter.freeze_time == 299 && fighter.rate_bonus_time == 299);
    assert(fighter.pending_time_stop == 2 && fighter.rate_scale == 0.25f);
    g_BackgroundManager = 0;
}

void TestSakuyaDial() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    for (int air = 0; air <= 1; ++air) {
        PrepareSakuya(fighter);
        fighter.position.y = air ? 240.0f : 0.0f;
        fighter.SetAction(air ? 653 : 603);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        effects.Check(fighter, 115, 617, air ? 398.0f : 158.0f, 1);
        fighter.SetSequence(1);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == 3 && fighter.action_values[0] == 98);
        assert(shots.front()->action == 853 && shots.front()->parameters[0] == 90);
        assert(shots.back()->parameters[0] == 330 && shots.back()->parameters[1] == 2);
        assert(shots.back()->parameters[2] == 8 && shots.back()->parameters[3] == 3);
        fighter.sequence_time = 60;
        fighter.Update();
        assert(shots.size() == 6 && shots.back()->parameters[0] == 338);
        fighter.sequence_time = 63;
        fighter.Update();
        assert(shots.size() == 6);
        fighter.sequence_time = 136;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.gravity.y == (air ? 0.35f : 0.0f));
        if (air) {
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.Update();
            assert(fighter.sequence == 4 && !fighter.speed.y);
        }
    }
    g_BackgroundManager = 0;
}

void TestSakuyaStreams() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    EffectTrace effects;
    const int action[] = {602, 605, 607};
    const int object[] = {852, 855, 857};
    for (int i = 0; i < 3; ++i) {
        PrepareSakuya(fighter);
        fighter.SetAction(action[i]);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        effects.Check(fighter, 115, 670, 85, 1);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.speed.x == 0.5f && fighter.speed.y == (i ? 0.9f : 1.0f));
        assert(fighter.gravity.y == 0.5f);
        if (!i) {
            assert(fighter.strike_immunity == 12);
        }
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == (i == 2 ? 1u : i == 1 ? 3u : 2u));
        assert(shots.front()->action == object[i]);
        if (i == 2) {
            assert(shots.front()->parameters[1] >= 15 && shots.front()->parameters[1] < 20);
            assert(shots.front()->parameters[2] == 1);
            fighter.sequence_time = 2;
            fighter.Update();
            assert(shots.size() == 2 && !shots.back()->parameters[2]);
            assert(shots.back()->parameters[1] >= 10 && shots.back()->parameters[1] < 15);
        } else {
            assert(shots.front()->position.x == 700 && shots.front()->position.y == 130);
            assert(!shots.front()->parameters[2] && shots.back()->parameters[2] == i + 1);
            if (i == 1) {
                std::list<CharacterObject*>::const_iterator it = shots.begin();
                ++it;
                assert(!(*it)->position.x && (*it)->position.y > -100 && (*it)->position.y <= 300);
            }
        }
        fighter.sequence_time = 91;
        fighter.Update();
        assert(fighter.sequence == 2);
        fighter.position.y = 0;
        fighter.speed.y = -3;
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.position.y && !fighter.speed.y);
    }
    g_BackgroundManager = 0;
}

void TestSakuyaTimeSign() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    PrepareSakuya(fighter);
    fighter.SetAction(611);
    BeforeNextSequence(fighter, 4);
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(fighter.freeze_time == 60 && fighter.pending_time_stop == 60);
    assert(shots.size() == 1 && shots.front()->action == 854);
    for (int i = 0; i < 7; ++i) {
        fighter.Update();
        assert(shots.size() == 3u + 2 * i);
        assert(shots.back()->action == 861 && shots.back()->parameters[0] == 80 - i * 25);
        assert(shots.back()->parameters[1] == 10 && shots.back()->parameters[3] == -2);
        fighter.Update();
    }
    fighter.Update();
    assert(shots.size() == 15 && fighter.action_values[0] == 7);
    fighter.sequence_time = 60;
    fighter.Update();
    assert(fighter.sequence == 5);
    g_BackgroundManager = 0;
}

void TestSakuyaFlight() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    EffectTrace effects;
    for (int aimed = 0; aimed <= 1; ++aimed) {
        PrepareSakuya(fighter);
        fighter.opponent = &opponent;
        fighter.position.y = 150;
        opponent.position.x = 640;
        opponent.position.y = 400;
        fighter.SetAction(aimed ? 217 : Character::kFlight);
        fighter.input.buttons[3] = 1;
        fighter.input.vertical = -1;
        fighter.action_values[0] = 11.9f;
        fighter.action_values[1] = 0;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_values[0] == 12 && fighter.action_data[1] == 90);
        assert(fighter.action_values[1] == (aimed ? 0.25f : 0.5f));
        assert(fighter.spirit == (aimed ? 985 : 990));
        assert(fighter.recharge_delay == (aimed ? 60 : 1));
        fighter.weather = Character::kFreeGuardEscape;
        fighter.Update();
        assert(fighter.action_values[1] == (aimed ? 1 : 1.5f));
        assert(fighter.spirit == (aimed ? 975 : 985));
        fighter.input.buttons[3] = 0;
        fighter.action_data[3] = aimed ? 19 : 9;
        fighter.Update();
        assert(fighter.sequence == 1);
        fighter.Update();
        assert(fighter.sequence == 5);
    }
}

void TestSakuyaStoryBurst() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    const int old_difficulty = g_Difficulty;
    const int count[] = {15, 20, 30, 40};
    const int step[] = {24, 18, 12, 12};
    for (int level = 0; level <= 3; ++level) {
        g_Difficulty = level;
        for (int air = 0; air <= 1; ++air) {
            PrepareSakuya(fighter);
            fighter.position.y = air ? 300.0f : 0.0f;
            fighter.SetAction(710 + air);
            if (air) {
                fighter.story_jump_speed.x = -2;
                fighter.story_jump_speed.y = 13;
                fighter.story_jump_gravity = 0.4f;
                BeforeNextSequence(fighter, 1);
                fighter.Update();
                assert(fighter.speed.x == -2 && fighter.speed.y == 13 && fighter.gravity.y == 0.4f);
                fighter.SetSequence(3);
                fighter.speed.y = -1;
            }
            BeforeNextFrame(fighter, 7);
            fighter.Update();
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            assert(static_cast<int>(shots.size()) == count[level]);
            if (air) {
                assert(!fighter.speed.x && !fighter.speed.y && !fighter.gravity.y);
            }
            int i = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++i) {
                assert((*it)->action == 900);
                assert((*it)->parameters[0] == (i % 30) * step[level]);
                assert((*it)->parameters[1] == (!level || i >= 30 ? 6 : 8));
            }
        }
    }
    g_Difficulty = old_difficulty;
}

void TestSakuyaStoryClocks() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    const int old_difficulty = g_Difficulty;
    const int count[] = {4, 5, 6, 8};
    for (int level = 0; level <= 3; ++level) {
        PrepareSakuya(fighter);
        g_Difficulty = level;
        fighter.SetAction(720);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(static_cast<int>(shots.size()) == count[level] + 3);
        assert(shots.front()->action == 901 && shots.front()->parameters[2] == 4);
        assert(shots.back()->layer == -1 && !shots.back()->parameters[2]);
        float angle = 0;
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = shots.begin();
             it != shots.end(); ++it, ++i) {
            if (i == 3) {
                angle = (*it)->parameters[0];
            }
            if (i >= 3) {
                assert((*it)->parameters[0] == angle + (i - 3) * (360 / count[level]));
                assert((*it)->parameters[1] == 15);
            }
        }
    }
    g_Difficulty = old_difficulty;
}

void TestSakuyaAimedStoryFan() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    opponent.position.x = 800;
    opponent.position.y = 300;
    const int old_difficulty = g_Difficulty;
    for (int level = 0; level <= 3; ++level) {
        PrepareSakuya(fighter);
        g_Difficulty = level;
        fighter.position.y = 300;
        fighter.opponent = &opponent;
        fighter.SetAction(721);
        fighter.SetSequence(3);
        BeforeNextFrame(fighter, 7);
        fighter.Update();
        assert(fighter.action_data[0] == 1 && !fighter.action_values[1]);
        fighter.SetSequence(4);
        const int count = 4 + level * 2;
        for (int wave = 0; wave < count; ++wave) {
            fighter.sequence_time = wave * 4;
            fighter.Update();
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            assert(shots.size() == (wave + 1) * 3u);
            assert(shots.front()->parameters[0] == -15 && shots.back()->parameters[0] == 15);
            assert(shots.back()->action == 901 && shots.back()->parameters[1] == 15 - wave);
            assert(shots.back()->parameters[2] == 7);
        }
        fighter.sequence_time = 4 * count;
        fighter.Update();
        assert(fighter.action_values[1] == count && fighter.objects->Active().size() == 3u * count);
        fighter.sequence_time = 61;
        fighter.Update();
        assert(fighter.sequence == 5);
        BeforeNextFrame(fighter, 1);
        fighter.Update();
        assert(fighter.gravity.y == 0.25f);
    }
    g_Difficulty = old_difficulty;
}

void TestSakuyaFrozenColumns() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    const int old_difficulty = g_Difficulty;
    for (int level = 0; level <= 3; ++level) {
        PrepareSakuya(fighter);
        fighter.opponent = &opponent;
        g_Difficulty = level;
        fighter.SetAction(730);
        fighter.SetSequence(1);
        fighter.sequence_time = 40;
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(fighter.freeze_time == 60 && opponent.render_mode == kGrayscale);
        assert(shots.size() == 1 && shots.front()->action == 854);
        fighter.sequence_time = 100;
        fighter.Update();
        assert(fighter.sequence == 2);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(shots.size() == (level >= 2 ? 16u : 12u));
        const CharacterObject& last = *shots.back();
        assert(last.action == 920 && last.parameters[2] == (level == 3 ? 0 : 1));
        assert(last.parameters[1] >= 3 && last.parameters[1] < 6);
        assert(last.position.x >= 590 && last.position.x < 790);
        const int min_y = (level >= 2 ? -5 + 6 * 30 : 25 + 4 * 30) - 10;
        assert(last.position.y >= min_y && last.position.y < min_y + 20);
    }
    g_Difficulty = old_difficulty;
}

void TestSakuyaFrozenCircle() {
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);
    opponent.position.x = 600;
    const int old_difficulty = g_Difficulty;
    for (int level = 0; level <= 3; ++level) {
        PrepareSakuya(fighter);
        fighter.opponent = &opponent;
        g_Difficulty = level;
        fighter.SetAction(740);
        fighter.SetSequence(1);
        fighter.sequence_time = level == 3 ? 59 : 69;
        fighter.Update();
        assert(fighter.sequence == 1 && !fighter.freeze_time);
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.freeze_time == 60);
        fighter.SetSequence(3);
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        const int variant[] = {2, 1, 1, 0};
        for (int i = 0; i < 20; ++i) {
            fighter.sequence_time = 2 * i;
            fighter.Update();
            assert(shots.size() == 1u + (i + 1) * (level >= 2 ? 2 : 1));
            const CharacterObject& shot = *shots.back();
            assert(shot.action == 930 && shot.parameters[0] == i * 18 + (level >= 2 ? 9 : 0));
            assert(shot.parameters[1] == 3 && shot.parameters[2] == variant[level]);
        }
        fighter.sequence_time = 40;
        fighter.Update();
        assert(shots.size() == (level >= 2 ? 41u : 21u) && fighter.action_values[0] == 20);
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 4);
        fighter.sequence_time = 8;
        fighter.Update();
        assert(fighter.sequence == 5);
    }
    g_Difficulty = old_difficulty;
}

// The retail difficulty and skill tables have no entry for an invalid index.
// Exercise the deterministic fallback only in ordinary builds.
void TestSakuyaInvalidLevels() {
#ifndef TH123_MATCH_RETAIL_LAYOUT
    Setup setup(kSakuya);
    Sakuya fighter(&setup);
    Sakuya opponent(&setup);
    PrepareSakuya(opponent);

    for (int button = 1; button <= 2; ++button) {
        PrepareSakuya(fighter);
        fighter.SetAction(519 + button);
        fighter.skill_levels[1] = -1;
        fighter.action_data[0] = static_cast<short>(button);
        fighter.Update();
        assert(fighter.objects->Active().empty());
        assert(!fighter.action_values[0] && !fighter.action_data[1]);
    }

    const int old_difficulty = g_Difficulty;
    g_Difficulty = 4;
    PrepareSakuya(fighter);
    fighter.opponent = &opponent;
    fighter.SetAction(740);
    fighter.SetSequence(1);
    fighter.sequence_time = 69;
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.freeze_time);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.freeze_time == 60);
    fighter.SetSequence(3);
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(shots.size() == 2 && shots.back()->parameters[2] == 2);
    g_Difficulty = old_difficulty;
#endif
}

void TestSakuyaUpdate() {
    TestSakuyaSlowTime();
    TestSakuyaFreezeTime();
    TestSakuyaOverlappingClocks();
    TestSakuyaRollingStrike();
    TestSakuyaJump();
    TestSakuyaSweepLanding();
    TestSakuyaFanAngles();
    TestSakuyaChargedFan();
    TestSakuyaColumns();
    TestSakuyaDescendingVolley();
    TestSakuyaRingSkill();
    TestSakuyaOrbit();
    TestSakuyaSpread();
    TestSakuyaThrowKnife();
    TestSakuyaKnifeVolleys();
    TestSakuyaKnifeWall();
    TestSakuyaVanish();
    TestSakuyaCounter();
    TestSakuyaClockDash();
    TestSakuyaTimeCards();
    TestSakuyaDial();
    TestSakuyaStreams();
    TestSakuyaTimeSign();
    TestSakuyaFlight();
    TestSakuyaStoryBurst();
    TestSakuyaStoryClocks();
    TestSakuyaAimedStoryFan();
    TestSakuyaFrozenColumns();
    TestSakuyaFrozenCircle();
    TestSakuyaInvalidLevels();
}

} // namespace
