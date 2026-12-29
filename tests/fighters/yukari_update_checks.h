#pragma once

namespace {

void PrepareYukari(Yukari& fighter) {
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

void TestYukariGuardPairs() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Yukari opponent(&setup);
    PrepareYukari(fighter);
    PrepareYukari(opponent);
    fighter.opponent = &opponent;
    fighter.hit_stop = 1;
    fighter.direction = -1;
    const short actions[] = {150, 154, 158};
    const int x[] = {560, 580, 565};
    const int y[] = {130, 80, 140};
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(actions[i]);
        fighter.objects->ClearObjects();
        fighter.guard_effect_active = 0;
        fighter.Update();
        fighter.Update();
        const std::list<CharacterObject*>& pair = fighter.objects->Active();
        assert(fighter.guard_effect_active && pair.size() == 2);
        assert(pair.front()->action == 998 && pair.back()->action == 998);
        assert(pair.front()->parameters[0] == 10 && pair.back()->parameters[0] == -10);
        assert(pair.front()->position.x == x[i] && pair.back()->position.x == x[i]);
        assert(pair.front()->position.y == y[i] && pair.back()->position.y == y[i]);
        assert(!fighter.frame_time && !fighter.sequence_time);
    }

    // Both KO checks precede hit stop and the opponent's time stop.
    fighter.skill_111_count = 2;
    fighter.hp = 0;
    fighter.Update();
    assert(!fighter.skill_111_count && !fighter.frame_time);
    fighter.skill_111_count = 3;
    fighter.hp = 8000;
    fighter.hit_stop = 0;
    opponent.hp = 0;
    opponent.time_stop = 1;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 100);
    assert(!fighter.skill_111_count && !fighter.frame_time);
}

void TestYukariImpact() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    fighter.SetAction(71);
    fighter.position.y = 120;
    fighter.clamp_horizontal = fighter.clamp_vertical = false;
    fighter.SetSequence(1);
    fighter.speed.y = 1;
    fighter.Update();
    assert(fighter.clamp_horizontal && fighter.clamp_vertical);
    assert(fighter.hit_effect_active && fighter.sequence == 2);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& marker = *fighter.objects->Active().front();
    assert(marker.action == 999 && marker.layer == -1);
    fighter.SetSequence(1);
    fighter.speed.y = 3;
    fighter.Update();
    assert(fighter.speed.y == 2 && fighter.sequence == 1);
    assert(fighter.objects->Active().size() == 1);
    fighter.ResetRound();
    assert(!fighter.hit_effect_active);
    fighter.objects->ClearObjects();
    fighter.SetAction(89);
    assert(fighter.hit_effect_active && fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->layer == 1);
    fighter.action_data[0] = 400;
    fighter.action_data[1] = -800;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 1 && fighter.speed.y == 2);
    assert(fighter.gravity.y == 0.25f && fighter.center.y == 85);
}

void TestYukariSteering() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    fighter.SetAction(Character::kFlight);
    fighter.position.y = 700;
    fighter.input.buttons[3] = 1;
    fighter.input.vertical = -1;
    fighter.action_values[0] = 9.9f;
    fighter.action_values[1] = 84;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_values[0] == 10 && fighter.action_values[1] == 85);
    assert(fighter.spirit == 990 && !fighter.speed.y && fighter.action_data[2] == 6);
    fighter.weather = Character::kFreeGuardEscape;
    fighter.position.y = 100;
    fighter.Update();
    assert(fighter.action_values[1] == 88 && fighter.action_data[2] == 5);
    assert(fighter.spirit == 985 && fighter.speed.y > 9 && fighter.speed.y <= 10);
    fighter.action_data[3] = 9;
    fighter.input.buttons[3] = 0;
    fighter.Update();
    assert(fighter.action_data[3] == 10 && fighter.sequence == 3);
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.spirit == 975);
}

void TestYukariFan() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Yukari target(&setup);
    PrepareYukari(fighter);
    PrepareYukari(target);
    fighter.opponent = &target;
    target.position.x = 800;
    EffectTrace effects;
    for (int air = 0; air < 2; ++air) {
        for (int charged = 0; charged < 2; ++charged) {
            fighter.objects->ClearObjects();
            fighter.position.y = target.position.y = air ? 100.0f : 0.0f;
            fighter.input.buttons[1] = charged;
            fighter.spirit = 1000;
            fighter.card_gauge = 0;
            fighter.SetAction(air ? 404 : 400);
            BeforeNextFrame(fighter, 2);
            fighter.Update();
            assert(fighter.sequence == charged && fighter.objects->Active().empty());
            if (charged) {
                effects.Check(fighter, 62, 670, fighter.position.y + 190, 1);
            }
            BeforeNextFrame(fighter, charged ? 2 : 3);
            fighter.Update();
            assert(fighter.action_data[0] == 1 && fighter.action_values[2] == 0);
            assert(fighter.spirit == (air ? 1000 : 800));
            if (air && charged) {
                fighter.Update();
                assert(fighter.objects->Active().empty() && fighter.spirit == 1000);
            }
            int width = charged ? 5 : 3;
            for (int tick = 0; tick < 18; ++tick) {
                fighter.Update();
                int waves = tick < 15 ? tick / 3 + 1 : 5;
                assert(fighter.action_data[2] == waves && fighter.card_gauge == waves * 10);
                assert(fighter.objects->Active().size() == static_cast<unsigned>(width * waves));
                assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
            }
            int index = 0;
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++index) {
                const CharacterObject& shot = **it;
                int angle = -20 + (index / width) * 10 + (index % width - width / 2) * 15;
                assert(shot.action == 800 && shot.parameters[0] == angle);
                assert(shot.parameters[1] == 10 && !shot.parameters[2]);
                assert(shot.position.x == 722 && shot.position.y == (air ? 204 : 135));
            }
        }
    }
}

void TestYukariLowFan() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    for (int air = 0; air < 2; ++air) {
        fighter.objects->ClearObjects();
        fighter.spirit = 1000;
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.direction = -1;
        fighter.SetAction(air ? 406 : 402);
        fighter.Update();
        assert(fighter.objects->Active().size() == 1);
        const CharacterObject& fan = *fighter.objects->Active().back();
        assert(fan.action == 800 && fan.layer == -1 && fan.parameters[2] == 3);
        assert(fan.position.y == (air ? 230 : 0));
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(fighter.spirit == (air ? 1000 : 800));
        for (int i = 0; i <= 12; ++i) {
            fighter.Update();
        }
        assert(fighter.spirit == 800 && fighter.objects->Active().size() == 16);
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(last.position.x == 560 && last.position.y == (air ? 240 : -20));
        assert(last.parameters[0] == (air ? 50 : -50));
        assert(last.parameters[1] == 10 && last.parameters[2] == (air ? 2 : 1));
    }
}

void TestYukariHeavyVolley() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const short actions[] = {410, 411, 412, 414, 415, 416};
    for (int i = 0; i < 6; ++i) {
        const bool air = i >= 3;
        const bool vertical = i == 1 || i == 4;
        fighter.objects->ClearObjects();
        fighter.card_gauge = 0;
        fighter.spirit = 1000;
        fighter.position.y = air ? 120.0f : 0.0f;
        fighter.direction = -1;
        fighter.SetAction(actions[i]);
        BeforeNextFrame(fighter, i == 2 ? 3 : 4);
        fighter.Update();
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == (vertical ? 6u : 5u));
        assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.recharge_delay == 60);
        if (air) {
            assert(fighter.speed.x == -5 && fighter.speed.y == 7.5f && fighter.gravity.y == 0.5f);
        }
        int j = 0;
        for (std::list<CharacterObject*>::const_iterator it = shots.begin();
             it != shots.end(); ++it, ++j) {
            const CharacterObject& shot = **it;
            assert(shot.action == 801 && shot.direction == -1);
            assert(shot.position.x == (air || i == 2 ? 565 : 463));
            assert(shot.position.y == (air ? 205 : i == 2 ? 50 : 90));
            if (vertical) {
                assert(shot.parameters[0] == (j < 3 ? -90 : 90) && shot.parameters[1] == 10);
                assert(shot.parameters[2] == (j < 3 ? 5 : 6));
                assert(shot.parameters[3] == 10 + j % 3 * 5);
            } else if (i == 2) {
                assert(!shot.parameters[0] && shot.parameters[1] == 10 && !shot.parameters[2]);
                assert(shot.parameters[3] == 10 + j * 5);
            } else {
                assert(shot.parameters[0] == (i == 5 ? 120 : 90));
                assert(shot.parameters[1] == (j < 2 ? 10 : j < 4 ? -10 : 0));
                assert(!shot.parameters[2] && shot.parameters[3] == (j == 4 ? 0 : 5 + j % 2 * 5));
            }
        }
    }
}

void TestYukariGapSkills() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    for (int offset = 0; offset < 4; ++offset) {
        const bool air = offset >= 2;
        const bool distant = (offset & 1) != 0;
        fighter.objects->ClearObjects();
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.direction = -1;
        fighter.spirit = 1000;
        fighter.card_gauge = 0;
        fighter.SetAction(500 + offset);
        BeforeNextFrame(fighter, offset ? 4 : 3);
        fighter.Update();
        assert(fighter.skill_index == 0 && fighter.spirit == 800 && fighter.card_gauge == 50);
        assert(fighter.objects->Active().size() == 1 && fighter.recharge_delay == 120);
        const CharacterObject& gap = *fighter.objects->Active().front();
        assert(gap.action == 810 && gap.position.x == (distant ? 40 : 340));
        assert(gap.position.y == (air ? 640 : 0));
        fighter.objects->ClearObjects();
        fighter.input.buttons[distant ? 2 : 1] = 1;
        fighter.SetAction(510 + offset);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        effects.Check(fighter, 62, 680, fighter.position.y + 158, 1);
        assert(fighter.sequence == 1 && fighter.objects->Active().empty());
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.skill_index == 8 && fighter.spirit == 600 && fighter.card_gauge == 100);
        assert(fighter.objects->Active().size() == 1);
        const CharacterObject& gate = *fighter.objects->Active().front();
        assert(gate.action == 812 && gate.parameters[2] == 4);
        assert(gate.position.x == (distant ? 240 : 440));
        assert(gate.position.y == fighter.position.y + (distant ? 360 : 120));
        if (air) {
            BeforeNextFrame(fighter, 5);
            fighter.Update();
            assert(fighter.gravity.y == 0.5f);
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.frame && !fighter.frame_time);
            assert(!fighter.speed.y && !fighter.position.y);
        }
    }
}

void TestYukariSpinLaunch() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    for (int level = 2; level <= 3; ++level) {
        fighter.objects->ClearObjects();
        fighter.position.y = 0;
        fighter.SetAction(520);
        fighter.skill_levels[1] = level;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.speed.y == 20 && fighter.gravity.y == 0.75f);
        assert(fighter.center.x == 0 && fighter.center.y == 135);
        const CharacterObject& spin = *fighter.objects->Active().back();
        assert(spin.action == 815 && spin.parameters[2] == level - 1);
        fighter.position.y = 100;
        fighter.speed.y = 6;
        fighter.collision = AttackObject::kHitContact;
        fighter.action_data[0] = 4;
        fighter.Update();
        assert(fighter.speed.y == 10 && fighter.rotation.z == -40);
        assert(fighter.action_data[0] == (level == 2 ? 5 : 0));
        assert(fighter.collision == (level == 2 ? AttackObject::kHitContact
                                                : AttackObject::kNoContact));
        BeforeNextSequence(fighter, 2);
        fighter.Update();
        assert(!fighter.rotation.z);
    }
}

void TestYukariTraps() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    for (int i = 0; i < 4; ++i) {
        const bool air = i >= 2;
        const bool distant = (i & 1) != 0;
        for (int charged = 0; charged <= 1; ++charged) {
            fighter.objects->ClearObjects();
            fighter.position.y = air ? 150.0f : 0.0f;
            fighter.input.buttons[distant ? 2 : 1] = charged;
            fighter.SetAction(545 + i);
            BeforeNextFrame(fighter, 6);
            fighter.Update();
            assert(fighter.sequence == charged && fighter.objects->Active().empty());
            BeforeNextFrame(fighter, charged ? 2 : 7);
            fighter.Update();
            assert(fighter.skill_index == 6 && fighter.skill_106_count == 2 * i + charged + 1);
            const CharacterObject& trap = *fighter.objects->Active().back();
            assert(trap.action == 821 && trap.parameters[1] == fighter.skill_106_count);
            assert(trap.position.x == 705 + 300 * distant + 150 * charged);
            assert(trap.position.y == (air ? 250 : 100));
        }
    }
}

void TestYukariGapTravel() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const int rows[][4] = {
        // Facing, horizontal input, starting x, exit x
        {1, 1, 640, 980}, {-1, -1, 500, 200}, {1, -1, 640, 340},
        {-1, 1, 640, 940}, {1, 0, 640, 890}, {-1, 0, 640, 390}
    };
    for (int i = 0; i < 6; ++i) {
        fighter.objects->ClearObjects();
        fighter.direction = rows[i][0];
        fighter.input.horizontal = rows[i][1];
        fighter.position.x = static_cast<float>(rows[i][2]);
        fighter.SetAction(i & 1 ? 562 : 560);
        BeforeNextFrame(fighter, 7);
        fighter.Update();
        assert(fighter.position.x == rows[i][3] && !fighter.position.y);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[0] == 1 && fighter.speed.x == 20 && fighter.scale.x == 1);
        assert(fighter.strike_immunity == 6 && fighter.projectile_immunity == 6);
        const CharacterObject& gap = *fighter.objects->Active().back();
        assert(gap.action == 825 && gap.layer == -1 && gap.parameters[2] == 1);
        assert(gap.position.x == rows[i][3] + fighter.direction * 70);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.action_data[0] == 2 && fighter.collision_limit == 1);
    }
}

void TestYukariPortal() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    fighter.SetAction(565);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    const std::list<CharacterObject*>& objects = fighter.objects->Active();
    assert(objects.size() == 3);
    const float speed[] = {0, 0.5f, 0.25f};
    int rim = 0;
    for (std::list<CharacterObject*>::const_iterator it = objects.begin();
         it != objects.end(); ++it, ++rim) {
        const CharacterObject& gap = **it;
        assert(gap.action == 826 && gap.layer == -1 && gap.parameters[0] == 0);
        assert(gap.parameters[1] == speed[rim] && gap.parameters[2] == (rim ? 4 : 6));
    }
    fighter.objects->ClearObjects();
    fighter.skill_levels[7] = 4;
    fighter.input.buttons[1] = 1;
    fighter.input.horizontal = 1;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.mask && fighter.mask->position.x == 640 && fighter.mask->position.y == 0);
    assert(!fighter.clamp_horizontal && !fighter.clamp_vertical);
    assert(fighter.position.y == -250 && fighter.speed.x == 6);
    fighter.duration = 100;
    fighter.input.buttons[1] = 0;
    fighter.Update();
    assert(fighter.frame_time == 1 && !fighter.charging);
    fighter.Update();
    assert(fighter.frame_time == 75 && !fighter.speed.x);
    fighter.frame_time = 84;
    fighter.Update();
    assert(fighter.frame == 1 && !fighter.frame_time);
    assert(objects.size() == 3);
    assert(objects.front()->action == 826 && objects.front()->parameters[2] == 4);
    assert(objects.back()->layer == 1 && objects.back()->position.y == -120);
    BeforeNextSequence(fighter, 2);
    fighter.Update();
    assert(fighter.speed.y == 23.75f && fighter.gravity.y == 1.25f);
    fighter.position.y = 20;
    fighter.speed.y = -1;
    fighter.Update();
    assert(!fighter.mask && fighter.sequence == 2);
    fighter.position.y = 0;
    fighter.Update();
    assert(fighter.sequence == 3 && fighter.clamp_horizontal && fighter.clamp_vertical);
}

void TestYukariLocations() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const int x[] = {540, 640, 850};
    const int y[] = {0, 80, 200};
    for (int i = 0; i < 3; ++i) {
        fighter.position.x = static_cast<float>(x[i]);
        fighter.position.y = static_cast<float>(y[i]);
        fighter.SetAction(i ? 572 : 570);
        BeforeNextFrame(fighter, 7);
        fighter.Update();
        assert(fighter.skill_111_count == i + 1);
        assert(fighter.saved_x[i] == x[i] && fighter.saved_y[i] == y[i]);
        const CharacterObject& marker = *fighter.objects->Active().back();
        assert(marker.action == 827 && marker.layer == -1 && marker.parameters[3] == i + 1);
        assert(marker.position.x == x[i] && marker.position.y == y[i] + 228);
    }
    assert(fighter.spirit == 400 && fighter.card_gauge == 75 && fighter.recharge_delay == 60);
    for (int i = 2; i >= 0; --i) {
        fighter.SetAction(i ? 573 : 571);
        fighter.position.x = 40;
        fighter.position.y = 100;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.position.x == x[i] && fighter.position.y == y[i]);
        assert(fighter.skill_111_count == i);
    }
    fighter.ResetRound();
    assert(!fighter.skill_111_count);
    for (int i = 0; i < 3; ++i) {
        assert(!fighter.saved_x[i] && !fighter.saved_y[i]);
    }
}

void TestYukariSpells() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    fighter.direction = -1;
    fighter.SetAction(600);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    effects.Check(fighter, 115, 695, 122, 1);
    assert(fighter.pending_time_stop == 40 && fighter.background_time == 2);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    const CharacterObject& first = *fighter.objects->Active().back();
    assert(first.action == 850 && first.position.x == 490 && first.position.y == 145);

    fighter.objects->ClearObjects();
    fighter.SetAction(602);
    fighter.input.horizontal = 1;
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.objects->Active().empty());
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    const CharacterObject& back = *fighter.objects->Active().back();
    assert(back.action == 852 && back.direction == 1 && back.parameters[1] == 14);

    fighter.objects->ClearObjects();
    fighter.SetAction(605);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    assert(shots.size() == 4);
    const int angles[] = {0, 90, -90, 180};
    int i = 0;
    for (std::list<CharacterObject*>::const_iterator it = shots.begin(); it != shots.end(); ++it) {
        const CharacterObject& shot = **it;
        assert(shot.action == 855 && shot.direction == 1 && shot.layer == 1);
        assert(shot.position.x == 540 && shot.position.y == 115);
        assert(shot.parameters[0] == angles[i] && shot.parameters[1] == 20);
        ++i;
    }
    g_BackgroundManager = 0;
}

void TestYukariShower() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const short actions[] = {606, 608, 656, 658};
    for (int i = 0; i < 4; ++i) {
        fighter.objects->ClearObjects();
        fighter.position.y = i >= 2 ? 100.0f : 0.0f;
        fighter.SetAction(actions[i]);
        fighter.SetSequence(1);
        fighter.sequence_time = 40;
        fighter.action_data[0] = 10;
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time && fighter.action_data[0] == 10);
        assert(fighter.objects->Active().empty());
        fighter.duration = 100;
        fighter.action_data[0] = 1;
        for (int t = 1; t <= 61; ++t) {
            fighter.sequence_time = 0;
            fighter.Update();
        }
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == (i & 1 ? 12u : 30u));
        assert(fighter.action_data[0] == 62);
        int index = 0;
        for (std::list<CharacterObject*>::const_iterator it = shots.begin();
             it != shots.end(); ++it, ++index) {
            const CharacterObject& shot = **it;
            assert(shot.action == (i & 1 ? 858 : 856) && shot.layer == -1);
            assert(!shot.parameters[0] && shot.parameters[1] == index && !shot.parameters[2]);
            if (i & 1) {
                assert(shot.position.x >= 100 && shot.position.x < 1180);
                assert(shot.position.y >= 100 && shot.position.y < 580);
            } else {
                assert(shot.position.x > 440 && shot.position.x <= 740);
                assert(shot.position.y > fighter.position.y - 50);
                assert(shot.position.y <= fighter.position.y + 350);
            }
        }
        fighter.sequence_time = i & 1 ? 20 : 80;
        fighter.Update();
        assert(fighter.sequence == 3 && !fighter.sequence_time);
    }
    g_BackgroundManager = 0;
}

void TestYukariTargeting() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Yukari target(&setup);
    PrepareYukari(fighter);
    PrepareYukari(target);
    fighter.opponent = &target;
    target.position.x = 520;
    target.position.y = 120;
    const int old_difficulty = g_Difficulty;
    const short actions[] = {607, 657, 740, 740, 740, 740};
    const int count[] = {4, 4, 3, 3, 4, 5};
    for (int i = 0; i < 6; ++i) {
        fighter.objects->ClearObjects();
        fighter.position.y = i == 1 ? 100.0f : 0.0f;
        fighter.SetAction(actions[i]);
        if (i >= 2) {
            g_Difficulty = i - 2;
        }
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(fighter.action_data[0] == 1 && fighter.objects->Active().empty());
        SeedRandom(5489);
        fighter.duration = 40;
        for (int tick = 0; tick < 30; ++tick) {
            fighter.Update();
        }
        const std::list<CharacterObject*>& shots = fighter.objects->Active();
        assert(shots.size() == static_cast<unsigned>(count[i]));
        assert(shots.front()->position.x == 520 && shots.front()->position.y == 220);
        assert(fighter.action_data[1] == 30 && fighter.action_data[2] == 6);
        std::list<CharacterObject*>::const_iterator it = shots.begin();
        for (++it; it != shots.end(); ++it) {
            const CharacterObject& shot = **it;
            assert(shot.action == (i < 2 ? 857 : 930));
            assert(shot.position.x >= (i == 0 ? 200 : 520));
            assert(shot.position.x < (i == 0 ? 840 : 1160));
            assert(shot.position.y >= -50 && shot.position.y < 340);
        }
    }
    g_Difficulty = old_difficulty;
    g_BackgroundManager = 0;
}

void TestYukariStoryRings() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const int old_difficulty = g_Difficulty;
    const int intervals[] = {90, 72, 72, 60};
    const int second[] = {0, 3, 2, 2};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.SetAction(710);
        fighter.SetSequence(3);
        fighter.speed.y = 0;
        fighter.gravity.y = 0.25f;
        fighter.position.y = 180;
        fighter.duration = 500;
        for (int t = 0; t < 390; ++t) {
            fighter.Update();
            assert(!fighter.speed.y && fighter.action_data[0] == 1);
            const std::list<CharacterObject*>& shots = fighter.objects->Active();
            if (t % intervals[level]) {
                assert(shots.empty());
                continue;
            }
            int wave = t / intervals[level];
            bool extra = second[level] && wave % second[level] == 0;
            assert(shots.size() == (extra ? 24u : 12u));
            int i = 0;
            for (std::list<CharacterObject*>::const_iterator it = shots.begin();
                 it != shots.end(); ++it, ++i) {
                const CharacterObject& shot = **it;
                assert(shot.action == 900 && shot.position.y == 280);
                assert(shot.parameters[0] == i % 12 * 30 && shot.parameters[2] == i / 12);
                assert(shot.direction == (wave % (i < 12 ? 2 : 4) ? -1 : 1));
            }
            fighter.objects->ClearObjects();
        }
        fighter.Update();
        assert(fighter.sequence == 4 && fighter.gravity.y == 0.15f && !fighter.sequence_time);
    }
    g_Difficulty = old_difficulty;
}

void TestYukariStoryTimers() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const int old_difficulty = g_Difficulty;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.SetAction(730);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.scatter_timer == 180 + level * 30);
        fighter.sequence_time = 120;
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        fighter.SetAction(741);
        fighter.edge_step = 27;
        BeforeNextFrame(fighter, 6);
        fighter.Update();
        assert(fighter.edge_timer == 45 + level * 35 && !fighter.edge_step);
    }
    g_Difficulty = old_difficulty;
}

void TestYukariEntrance() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    fighter.SetAction(771);
    fighter.channels.alpha = 5;
    fighter.Update();
    assert(!fighter.channels.alpha && fighter.action == 771);
    fighter.Update();
    assert(fighter.action == 750 && fighter.position.x == 640 && fighter.position.y == 200);
    fighter.hp = 30;
    fighter.story_card_captured = false;
    fighter.SetSequence(1);
    fighter.duration = 200;
    fighter.action_data[1] = 59;
    fighter.Update();
    assert(fighter.story_card_captured && fighter.hp == fighter.max_hp);
    assert(fighter.channels.alpha == 5 && fighter.background_time == -1);
    fighter.channels.alpha = 250;
    fighter.Update();
    assert(fighter.channels.alpha == 255 && !fighter.action_data[0]);
    fighter.Update();
    assert(fighter.action_data[0] == 1 && fighter.action_data[1] == 1);
    fighter.action_data[1] = 59;
    fighter.SetFrame(15);
    fighter.frame_time = fighter.duration - 1;
    // Update enters the next sequence. Restore the shared pattern we started on.
    CharacterPatternData* entrance = fighter.pattern;
    entrance->loop = true;
    fighter.Update();
    entrance->loop = false;
    assert(fighter.sequence == 2 && fighter.action_data[1] == 60);
    g_BackgroundManager = 0;
}

void TestYukariChargeStrike() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    EffectTrace effects;
    for (int charged = 0; charged <= 1; ++charged) {
        fighter.SetAction(302);
        fighter.input.buttons[0] = charged;
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.sequence == charged && fighter.charging == charged);
        if (charged) {
            effects.Check(fighter, 62, 548, 224, 1);
            BeforeNextFrame(fighter, 1);
            fighter.Update();
        }
        assert(fighter.speed.x == (charged ? 20 : 10) && !fighter.preserve_speed);
        BeforeNextFrame(fighter, charged ? 3 : 4);
        fighter.Update();
        assert(!fighter.speed.x);
    }
    fighter.SetAction(304);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    const CharacterObject& swing = *fighter.objects->Active().back();
    assert(swing.action == 848 && swing.parameters[2] == 6 && swing.layer == -1);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action == Character::kCrouching);
}

void TestYukariPortalBurst() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    const int old_difficulty = g_Difficulty;
    const int count[] = {0, 13, 18, 23};
    const int cap[] = {90, 70, 70, 60};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.objects->ClearObjects();
        fighter.SetAction(720);
        fighter.SetSequence(1);
        fighter.sequence_time = cap[level] - 2;
        fighter.duration = 100;
        fighter.position.y = 180;
        fighter.Update();
        assert(!fighter.frame);
        fighter.Update();
        assert(fighter.frame == 1 && fighter.speed.x == 6);
        assert(fighter.objects->Active().size() == 3);
        const CharacterObject& exit = *fighter.objects->Active().back();
        assert(exit.position.y == -70 && exit.parameters[2] == 9);
        fighter.objects->ClearObjects();
        fighter.SetSequence(2);
        fighter.Update();
        fighter.Update();
        const std::list<CharacterObject*>& burst = fighter.objects->Active();
        assert(burst.size() == static_cast<unsigned>(count[level]));
        for (std::list<CharacterObject*>::const_iterator it = burst.begin();
             it != burst.end(); ++it) {
            const CharacterObject& shot = **it;
            assert(shot.action == 910 && shot.parameters[2] == 12);
            assert(shot.position.x > 540 && shot.position.x <= 740 && shot.position.y == 180);
        }
    }
    g_Difficulty = old_difficulty;
}

void TestYukariTargetPortal() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Yukari opponent(&setup);
    PrepareYukari(fighter);
    PrepareYukari(opponent);
    fighter.opponent = &opponent;
    opponent.position.x = 913;
    opponent.position.y = 250;
    fighter.SetAction(566);
    fighter.skill_levels[7] = 4;
    fighter.input.buttons[2] = 1;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.mask && fighter.position.x == 640 && fighter.position.y == -250);
    fighter.objects->ClearObjects();
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(fighter.position.x == 913 && fighter.position.y == -290);
    assert(fighter.mask->position.x == 913 && fighter.mask->position.y == 0);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& gap = *fighter.objects->Active().back();
    assert(gap.action == 826 && gap.layer == -1 && gap.parameters[2] == 6);
    assert(gap.position.x == 913 && gap.position.y == 0);
    fighter.duration = 20;
    fighter.frame_time = 3;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.frame_time == 4 && fighter.position.y == -290);
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.frame_time && fighter.objects->Active().size() == 2);
    assert(fighter.speed.y == 34.15f && fighter.gravity.y == 0.85f);
    assert(fighter.speed.x == 0 && fighter.collision_limit == 1);
    fighter.position.y = 1;
    fighter.Update();
    assert(fighter.mask && fighter.clamp_vertical && fighter.clamp_horizontal);
    fighter.speed.y = 0;
    fighter.Update();
    assert(!fighter.mask && fighter.frame == 1);
}

void TestYukariForwardStrike() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    PrepareYukari(fighter);
    fighter.SetAction(321);
    fighter.preserve_speed = true;
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.speed.x == 5 && !fighter.preserve_speed);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& strike = *fighter.objects->Active().front();
    assert(strike.action == 848 && strike.layer == 1);
    assert(!strike.parameters[0] && !strike.parameters[1] && strike.parameters[2] == 5);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.speed.x == 3 && fighter.objects->Active().size() == 1);
}

void TestYukariFlightLanding() {
    Setup setup(kYukari);
    Yukari fighter(&setup);
    Yukari opponent(&setup);
    PrepareYukari(fighter);
    PrepareYukari(opponent);
    fighter.opponent = &opponent;
    opponent.position.x = 900;
    EffectTrace effects;
    fighter.SetAction(Character::kEscapeForward);
    effects.Check(fighter, 69, 640, 100, 1);
    effects.calls = 0;
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.preserve_speed && fighter.speed.x == 5.5f);
    assert(effects.calls == 2 && effects.last_id == 126);

    for (int aimed = 0; aimed <= 1; ++aimed) {
        const short flight = aimed ? 217 : Character::kFlight;
        fighter.SetAction(flight);
        fighter.position.y = -1;
        fighter.speed.y = -2;
        fighter.speed.x = 4;
        fighter.airborne = false;
        fighter.Update();
        assert(fighter.action == 215 && fighter.position.y == 0);
        assert(fighter.speed.x == 4 && !fighter.speed.y);
        assert(fighter.gravity.y == (aimed ? 0 : 0.6f));
        fighter.SetAction(flight);
        fighter.SetSequence(5);
        fighter.position.y = 0;
        fighter.speed.x = 4;
        fighter.Update();
        assert(fighter.action == Character::kLand && !fighter.position.y);
        assert(!fighter.speed.x && !fighter.speed.y);
    }
}

void TestYukariUpdate() {
    TestYukariGuardPairs();
    TestYukariImpact();
    TestYukariSteering();
    TestYukariFan();
    TestYukariLowFan();
    TestYukariHeavyVolley();
    TestYukariGapSkills();
    TestYukariSpinLaunch();
    TestYukariTraps();
    TestYukariGapTravel();
    TestYukariPortal();
    TestYukariLocations();
    TestYukariSpells();
    TestYukariShower();
    TestYukariTargeting();
    TestYukariStoryRings();
    TestYukariStoryTimers();
    TestYukariEntrance();
    TestYukariChargeStrike();
    TestYukariPortalBurst();
    TestYukariTargetPortal();
    TestYukariForwardStrike();
    TestYukariFlightLanding();
}

} // namespace
