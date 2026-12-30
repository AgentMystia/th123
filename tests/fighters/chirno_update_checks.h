#pragma once

namespace {

void PrepareChirno(Chirno& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(16, 0);
    fighter.objects->ClearObjects();
    fighter.hp = fighter.max_hp = 10000;
    fighter.spirit = 1000;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_chain_count = 0;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    std::memset(&fighter.input, 0, sizeof(fighter.input));
    std::memset(fighter.skill_levels, 0, sizeof(fighter.skill_levels));
}

void TestChirnoTimersAndMovement() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;

    // The buff runs down during hit stop, but the animation stays put.
    fighter.hit_stop = 1;
    fighter.effect_timer = 12;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 100);
    assert(fighter.effect_timer == 11 && !fighter.card_gain_scale && !fighter.frame_time);
    fighter.SetAction(610);
    fighter.SetSequence(1);
    fighter.Update();
    assert(fighter.effect_timer == 10);
    fighter.SetSequence(0);
    fighter.Update();
    assert(!fighter.effect_timer);
    fighter.SetAction(Character::kIdle);
    fighter.effect_timer = 20;
    target.hp = 0;
    fighter.Update();
    assert(!fighter.effect_timer);
    target.hp = 10000;
    fighter.hit_stop = 0;

    // The forward lunge and ice effect belong only to the first sequence.
    for (int sequence = 0; sequence <= 1; ++sequence) {
        fighter.SetAction(304);
        fighter.SetSequence(sequence);
        fighter.objects->ClearObjects();
        fighter.speed.x = 0;
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.objects->Active().size() == (sequence ? 0 : 1));
        if (!sequence) {
            assert(fighter.objects->Active().front()->action == 848);
            assert(fighter.objects->Active().front()->parameters[2] == 7);
        }
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(fighter.speed.x == (sequence ? 0 : 13));
    }
    for (int action = 306; action <= 309; ++action) {
        fighter.SetAction(action);
        fighter.position.y = -1;
        fighter.speed.x = 3;
        fighter.speed.y = -2;
        fighter.gravity.y = 0.5f;
        fighter.Update();
        assert(fighter.action == Character::kLand && !fighter.frame_time);
        assert(!fighter.position.y && !fighter.speed.x && !fighter.speed.y);
    }
}

void TestChirnoFlight() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    target.position.y = 100;
    EffectTrace effects;

    for (int tracking = 0; tracking <= 1; ++tracking) {
        const int action = tracking ? 217 : 214;
        const int minimum = tracking ? 20 : 10;
        for (int weather = 0; weather <= 1; ++weather) {
            fighter.position.y = 200;
            fighter.direction = 1;
            fighter.weather = weather ? Character::kFreeGuardEscape : Character::kNoWeather;
            fighter.recharge_delay = 0;
            fighter.spirit = 1000;
            fighter.SetAction(action);
            fighter.SetSequence(1);
            fighter.action_values[1] = 0;
            fighter.input.horizontal = 1;
            fighter.action_data[3] = minimum - 1;
            const int cost = (tracking ? 15 : 10) - (weather ? 5 : 0);
            fighter.Update();
            assert(fighter.sequence == 1 && fighter.action_data[3] == minimum);
            assert(fighter.spirit == 1000 - cost);
            assert(fighter.recharge_delay == (tracking && !weather ? 60 : 1));
            // Release exactly at the threshold leaves one last tick of flight.
            fighter.Update();
            assert(fighter.sequence == 5 && fighter.spirit == 1000 - 2 * cost);
            BeforeNextSequence(fighter, 6);
            fighter.Update();
            assert(fighter.action == Character::kFalling && !fighter.frame_time);
        }
    }
}

void TestChirnoChargeWindows() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    PrepareChirno(fighter);
    for (int heavy = 0; heavy <= 1; ++heavy) {
        const int button = heavy ? 2 : 1;
        fighter.input.buttons[button] = 0;
        fighter.SetAction(520 + heavy);
        fighter.SetSequence(1);
        fighter.sequence_time = 29;
        fighter.speed.x = 12.5f;
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.speed.x == 12.5f);
        fighter.Update();
        assert(fighter.sequence == 3 && !fighter.sequence_time);

        fighter.SetAction(540 + heavy);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        fighter.input.buttons[button] = 1;
        fighter.SetAction(540 + heavy);
        fighter.SetSequence(1);
        fighter.sequence_time = 5;
        fighter.input.buttons[button] = 0;
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.sequence_time == 6);
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);

        fighter.input.buttons[button] = 1;
        fighter.SetAction(540 + heavy);
        fighter.SetSequence(1);
        fighter.sequence_time = 58;
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.sequence_time == 59);
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
    }
}

void TestChirnoShots() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    const int charge[] = {0, 14, 15, 59, 60};
    const int count[] = {5, 1, 7, 7, 10};
    for (int i = 0; i < 5; ++i) {
        fighter.objects->ClearObjects();
        fighter.spirit = 1000;
        fighter.card_gauge = 0;
        fighter.SetAction(400);
        fighter.SetSequence(2);
        fighter.action_data[0] = charge[i];
        BeforeNextFrame(fighter, 1);
        fighter.Update();
        assert(fighter.spirit == 800 && fighter.card_gauge == 30 && fighter.recharge_delay == 45);
        assert(fighter.objects->Active().size() == count[i]);
        const CharacterObject& first = *fighter.objects->Active().front();
        assert(first.action == 800 && first.position.x == 711 && first.position.y == 107);
        assert(first.parameters[2] == 1);
    }
}

void TestChirnoIcicles() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    const int interval[] = {15, 12, 11, 10, 8};
    const int initial[] = {3, 4, 4, 5, 5};
    for (int action = 500; action <= 503; ++action) {
        const bool heavy = (action & 1) != 0;
        const int button = heavy ? 2 : 1;
        const int other = heavy ? 1 : 2;
        const int limit = heavy ? 15 : 10;
        fighter.position.y = action >= 502 ? 300 : 0;
        fighter.input.buttons[button] = 1;
        fighter.input.buttons[other] = 0;
        for (int level = 0; level <= 4; ++level) {
            fighter.objects->ClearObjects();
            fighter.skill_levels[0] = level;
            fighter.SetAction(action);
            assert(fighter.action_data[0] == initial[level]);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.sequence == 1 && !fighter.sequence_time);
            assert(fighter.objects->Active().size() == 1);
            assert(fighter.objects->Active().front()->action == 810);
            assert(fighter.action_data[1] == 1);
            fighter.action_data[0] = limit - 1;
            fighter.action_data[1] = interval[level] - 2;
            fighter.Update();
            assert(fighter.action_data[0] == limit - 1);
            fighter.Update();
            assert(fighter.action_data[0] == limit && fighter.objects->Active().size() == 2);
            assert(fighter.objects->Active().back()->parameters[2] == 10);
            fighter.action_data[1] = interval[level] - 1;
            fighter.Update();
            assert(fighter.action_data[0] == limit && fighter.objects->Active().size() == 2);
        }

        // C can only release after ten ticks. B releases immediately.
        fighter.input.buttons[button] = 0;
        fighter.sequence_time = 9;
        fighter.Update();
        if (heavy) {
            assert(fighter.sequence == 1 && fighter.sequence_time == 10);
            fighter.Update();
        }
        assert(fighter.sequence == 2 && !fighter.sequence_time);

        fighter.spirit = 1000;
        fighter.card_gauge = 0;
        fighter.objects->ClearObjects();
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.spirit == 800 && fighter.card_gauge == 50);
        assert(fighter.objects->Active().size() == 2);
        assert(fighter.objects->Active().front()->parameters[2] == 5);
        assert(fighter.objects->Active().back()->parameters[2] == 4);
        assert(fighter.action_data[0] == limit - 1 && fighter.action_data[3] == 1);

        // The opposite button cancels a level-one or higher charge.
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.input.buttons[button] = fighter.input.buttons[other] = 1;
        fighter.spirit = 1000;
        fighter.card_gauge = 0;
        fighter.Update();
        assert(fighter.sequence == 5 && fighter.recharge_delay == 120);
        assert(fighter.spirit == 800 && fighter.card_gauge == 20);
        if (action >= 502) {
            assert(fighter.gravity.y == 0.5f);
        }
    }
}

void TestChirnoIceSkills() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    for (int action = 530; action <= 533; ++action) {
        // Both emitters fire on even ticks. Their speed ranges differ.
        const unsigned int seed = 4000 + action;
        SeedRandom(seed);
        const float first_angle = static_cast<float>(RandomRange(360));
        const float first_speed = static_cast<float>(RandomRange(2) + 2);
        const float next_angle = static_cast<float>(RandomRange(360));
        const float next_speed = static_cast<float>(RandomRange(5) + 5);
        const unsigned int next_draw = RandomU32();
        SeedRandom(seed);
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.position.y = 200;
        fighter.SetSequence(action < 532 ? 3 : 1);
        fighter.Update();
        assert(RandomU32() == next_draw && fighter.objects->Active().size() == 2);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& second = *fighter.objects->Active().back();
        assert(first.action == 817 && first.parameters[2] == 2);
        assert(first.parameters[0] == first_angle && first.parameters[1] == first_speed);
        assert(second.action == 817 && second.parameters[2] == 3);
        assert(second.parameters[0] == next_angle && second.parameters[1] == next_speed);
        fighter.Update();
        assert(fighter.objects->Active().size() == 3);
    }

    fighter.position.y = 0;
    for (int action = 560; action <= 561; ++action) {
        fighter.objects->ClearObjects();
        fighter.spirit = 1000;
        fighter.card_gauge = 0;
        fighter.SetAction(action);
        fighter.SetSequence(1);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.objects->Active().empty() && fighter.spirit == 1000);
        fighter.SetSequence(0);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(fighter.spirit == 800 && fighter.card_gauge == 50);
        assert(fighter.objects->Active().size() == 9);
        const CharacterObject& first = *fighter.objects->Active().front();
        assert(first.action == 825 && first.parameters[0] == 22.5f);
        assert(first.parameters[1] == (action == 560 ? 18 : 25));
        assert(fighter.objects->Active().back()->parameters[2] == 3);
    }

    for (int action = 565; action <= 566; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.action_data[0] = 2;
        fighter.direction = -1;
        fighter.Update();
        assert(fighter.objects->Active().size() == 1);
        const CharacterObject& ice = *fighter.objects->Active().front();
        assert(ice.action == 826 && ice.parameters[0] == -60 && ice.parameters[2] == 6);
        assert(ice.position.x == (action == 565 ? 600 : 520) && ice.position.y == -120);
        assert(fighter.action_data[0] == 3);
    }
}

void TestChirnoLeap() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    PrepareChirno(fighter);
    for (int action = 570; action <= 573; ++action) {
        for (int level = 2; level <= 3; ++level) {
            fighter.objects->ClearObjects();
            fighter.spirit = 1000;
            fighter.card_gauge = 0;
            fighter.skill_levels[11] = level;
            fighter.SetAction(action);
            fighter.position.y = 80;
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.spirit == 800 && fighter.card_gauge == 50);
            assert(fighter.speed.x == (action & 1 ? 12.5f : 17.5f));
            assert(fighter.speed.y == (action & 1 ? 25 : 10));
            assert(fighter.sequence == (level == 3 ? 3 : 1));
            assert(fighter.objects->Active().size() == 1);
            assert(fighter.objects->Active().back()->parameters[2] == (level == 3 ? 10 : 7));

            fighter.position.y = -2;
            fighter.speed.y = -4;
            fighter.collision = AttackObject::kHitContact;
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.sequence_time && !fighter.position.y);
            assert(!fighter.speed.x && !fighter.speed.y && fighter.collision_limit == 1);
            assert(fighter.collision == AttackObject::kNoContact);
            assert(fighter.objects->Active().size() == 2);
            const CharacterObject& landing = *fighter.objects->Active().back();
            assert(landing.action == 827 && landing.position.y == 0);
            assert(!landing.parameters[0] && !landing.parameters[1]);
            assert(landing.parameters[2] == (level == 3 ? 12 : 9));
        }
    }
}

void TestChirnoSpells() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    PrepareChirno(fighter);
    BackgroundManager background;
    g_BackgroundManager = &background;
    // The ground and air spells both sample the timer after advancing.
    for (int action = 600; action <= 650; action += 50) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.position.y = action == 600 ? 0 : 200;
        fighter.SetSequence(3);
        fighter.sequence_time = 56;
        fighter.Update();
        assert(fighter.objects->Active().size() == 2);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& second = *fighter.objects->Active().back();
        assert(first.action == 850 && second.action == 850);
        assert(first.parameters[0] == second.parameters[0]);
        assert(first.parameters[1] == 40 && second.parameters[1] == 40);
        assert(first.parameters[2] == 5 && second.parameters[2] == 4);
        fighter.objects->ClearObjects();
        fighter.sequence_time = 59;
        fighter.Update();
        assert(fighter.objects->Active().empty());
        fighter.gravity.y = 1;
        fighter.sequence_time = 90;
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.sequence_time);
        assert(fighter.gravity.y == (action == 600 ? 1.0f : 0.5f));
    }

    const int variants[] = {6, 3, 4};
    for (int action = 607; action <= 608; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.position.y = 200;
        fighter.SetSequence(1);
        fighter.action_values[0] = -60;
        fighter.action_values[1] = 30;
        fighter.Update();
        assert(fighter.objects->Active().size() == (action == 607 ? 3 : 2));
        int i = 0;
        for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
             it != fighter.objects->Active().end(); ++it, ++i) {
            assert((*it)->action == action + 250);
            assert(!(*it)->parameters[1] && (*it)->parameters[2] == variants[i]);
        }
    }

    fighter.objects->ClearObjects();
    fighter.SetAction(770);
    fighter.cards = 0;
    fighter.hp = 10;
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.hp == fighter.max_hp && fighter.story_armor_state == 1);
    assert(fighter.objects->Active().size() == 2);
    assert(fighter.objects->Active().front()->action == 1201);
    const CharacterObject& armor = *fighter.objects->Active().back();
    assert(armor.action == 1202 && !armor.parameters[1] && armor.parameters[2] == 1);
    g_BackgroundManager = 0;
}

void TestChirnoStory() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    const int previous = g_Difficulty;
    const int intervals[][4] = {{90, 75, 75, 60}, {90, 75, 70, 60}};
    const int volley_sizes[][4] = {{6, 6, 18, 24}, {12, 20, 24, 30}};
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        for (int action = 710; action <= 711; ++action) {
            fighter.objects->ClearObjects();
            fighter.SetAction(action);
            fighter.SetSequence(1);
            fighter.action_data[0] = 0;
            fighter.action_data[1] = 60;
            const int interval = 5 - difficulty;
            // 711 has a thirty-tick delay even when the interval divides the timer.
            fighter.sequence_time = interval;
            fighter.Update();
            assert(fighter.objects->Active().size() == (action == 710 ? 2 : 0));
            fighter.objects->ClearObjects();
            fighter.sequence_time = 40 / interval * interval - 1;
            fighter.Update();
            assert(fighter.objects->Active().empty());
            fighter.Update();
            assert(fighter.objects->Active().size() == 2);
            assert(fighter.objects->Active().front()->parameters[2] == 5);
            assert(fighter.objects->Active().back()->parameters[2] == 4);
        }
        for (int i = 0; i < 2; ++i) {
            fighter.objects->ClearObjects();
            fighter.SetAction(720 + i);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.sequence == 1 && !fighter.sequence_time);
            assert(fighter.action_data[0] == intervals[i][difficulty]);
            assert(fighter.action_data[1] == (difficulty >= 2 ? 3 : 2));
            assert(fighter.objects->Active().size() == 1);
            fighter.objects->ClearObjects();
            fighter.action_data[1] = 1;
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.action_data[1]);
            assert(fighter.objects->Active().size() == volley_sizes[i][difficulty]);
            assert(fighter.objects->Active().front()->action == 910);
            assert(fighter.objects->Active().front()->parameters[2] == 5 + i);
            assert(fighter.objects->Active().back()->parameters[2] == 4);
        }
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // Invalid difficulties fall back to the shortest interval.
    g_Difficulty = 4;
    for (int action = 710; action <= 712; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.SetSequence(action == 712 ? 3 : 1);
        fighter.action_data[0] = 0;
        fighter.action_data[1] = 60;
        fighter.sequence_time = 32;
        fighter.Update();
        assert(fighter.objects->Active().size() == (action == 712 ? 3 : 2));
    }
    // Jumping straight to sequence 1 can bypass the interval setup.
    for (int action = 720; action <= 721; ++action) {
        fighter.objects->ClearObjects();
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.action_data[0] = static_cast<short>(720 - action);
        fighter.action_data[1] = 1;
        fighter.action_data[2] = 1;
        fighter.action_values[1] = 1;
        fighter.Update();
        assert(fighter.objects->Active().empty());
        assert(fighter.sequence_time == 1 && fighter.action_data[1] == 1);
    }
#endif
    g_Difficulty = previous;
}

void TestChirnoStoryTransitions() {
    Setup setup(kChirno);
    Chirno fighter(&setup);
    Chirno target(&setup);
    PrepareChirno(fighter);
    PrepareChirno(target);
    fighter.opponent = &target;
    target.position.x = 900;
    for (int action = 707; action <= 708; ++action) {
        fighter.SetAction(action);
        BeforeNextSequence(fighter, 16);
        fighter.Update();
        assert(fighter.action == Character::kStoryIdle && !fighter.frame_time);
    }

    const int saved = g_Difficulty;
    const int buildup[] = {240, 210, 180, 120};
    const int spread[] = {20, 30, 50, 60};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.SetAction(712);
        fighter.objects->ClearObjects();
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[1] == buildup[level]);
        assert(fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().back()->parameters[2] == 14);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(fighter.action_data[1] == 120);
        fighter.objects->ClearObjects();
        SeedRandom(617);
        const float angle = static_cast<float>(RandomRange(spread[level])) - 120;
        SeedRandom(617);
        fighter.sequence_time = 5 - level;
        fighter.Update();
        assert(fighter.objects->Active().size() == 3);
        assert(fighter.objects->Active().front()->parameters[0] == angle);
        assert(fighter.objects->Active().front()->parameters[2] == 7);
        assert(fighter.objects->Active().back()->parameters[2] == 4);
    }
    g_Difficulty = saved;

    // Return from movement to the airborne volley until the timeout or a KO.
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(715);
        fighter.action_data[0] = 0;
        fighter.counters[2] = i == 0 ? 599 : 600;
        target.hp = i == 2 ? 0 : 5000;
        BeforeNextSequence(fighter, 16);
        fighter.Update();
        assert(fighter.action == (i == 0 ? 711 : i == 1 ? 712 : Character::kFalling));
    }
}

void TestChirnoUpdate() {
    TestChirnoTimersAndMovement();
    TestChirnoFlight();
    TestChirnoChargeWindows();
    TestChirnoShots();
    TestChirnoIcicles();
    TestChirnoIceSkills();
    TestChirnoLeap();
    TestChirnoSpells();
    TestChirnoStory();
    TestChirnoStoryTransitions();
}

} // namespace
