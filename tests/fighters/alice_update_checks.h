#pragma once

namespace {

#ifndef TH123_MATCH_RETAIL_LAYOUT
void CheckDollAim(short action, char level, float expected) {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.SetAction(action);
    BeforeNextSequence(fighter, 1);
    fighter.skill_levels[11] = level;
    fighter.doll_counts[Alice::kPlaced] = 1;
    fighter.doll_x[0] = fighter.position.x + fighter.direction * 113;
    fighter.doll_y[0] = fighter.position.y + 115;
    fighter.spirit = 1000;
    fighter.Update();
    assert(fighter.spirit == 800);
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& shot = *fighter.objects->Active().front();
    const CharacterObject& flash = *fighter.objects->Active().back();
    assert(shot.action == 827 && flash.action == 827);
    assert(shot.parameters[0] == 0 && shot.parameters[1] == 30);
    assert(shot.parameters[2] == expected && !shot.parameters[3]);
    assert(!flash.parameters[0] && !flash.parameters[1]);
    assert(flash.parameters[2] == 2 && !flash.parameters[3]);
}

void TestDollAim() {
    CheckDollAim(570, 3, 0);
    CheckDollAim(570, 4, 3);
    CheckDollAim(571, 3, 5);
    CheckDollAim(571, 4, 6);
}
#endif

void TestAliceTicks() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.hit_stop = 1;
    fighter.orbit_angle = 358;
    fighter.doll_counts[Alice::kStored] = 3;
    fighter.doll_counts[Alice::kPlaced] = 2;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 100);
    assert(fighter.orbit_angle == 359 && !fighter.frame_time);
    assert(fighter.doll_counts[Alice::kStored] == 3 && fighter.doll_counts[Alice::kPlaced] == 2);
    fighter.hp = 0;
    fighter.Update();
    assert(!fighter.orbit_angle && !fighter.frame_time);
    assert(!fighter.doll_counts[Alice::kStored] && !fighter.doll_counts[Alice::kPlaced]);
}

void CheckBarrage(int action, bool charged, int level, int count) {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.SetAction(action);
    fighter.skill_levels[5] = static_cast<char>(level);
    fighter.input.buttons[action == 525 ? 1 : 2] = charged ? 1 : 0;
    if (charged) {
        fighter.SetSequence(2);
        BeforeNextFrame(fighter, 2);
    } else {
        BeforeNextFrame(fighter, 10);
    }
    fighter.spirit = 1000;
    SeedRandom(5489);
    fighter.Update();
    assert(fighter.spirit == 800);
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count));
    const unsigned after = RandomU32();
    SeedRandom(5489);
    for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it) {
        const CharacterObject& doll = **it;
        assert(doll.action == 816 && doll.direction == fighter.direction);
        const float angle = RandomRange(action == 525 ? 80 : 60) * 0.1f + (action == 525 ? 2 : 9);
        const float speed = RandomRange(70) * 0.1f + 21;
        assert(doll.parameters[0] == angle && doll.parameters[1] == speed);
        assert(!doll.parameters[2]);
    }
    assert(RandomU32() == after);
}

void TestBarrageCounts() {
    CheckBarrage(525, false, 2, 4);
    CheckBarrage(525, false, 3, 5);
    CheckBarrage(525, false, 4, 6);
    CheckBarrage(526, true, 3, 6);
    CheckBarrage(526, true, 4, 7);
    // The light charge keeps five dolls at ordinary levels. The last
    // two cases probe the higher thresholds in the action itself.
    CheckBarrage(525, true, 4, 5);
    CheckBarrage(525, true, 6, 5);
    CheckBarrage(525, true, 7, 6);
}

void TestAliceStoryVolley() {
    const int previous = g_Difficulty;
    const int counts[] = {4, 6, 8, 10};
    const int delay[] = {180, 150, 120, 120};
    for (int i = 0; i < 4; ++i) {
        g_Difficulty = i;
        Setup setup(kAlice);
        Alice fighter(&setup);
        Prepare(fighter);
        fighter.SetAction(711);
        BeforeNextSequence(fighter, 1);
        fighter.sequence_time = 79;
        fighter.Update();
        assert(fighter.sequence == 1 && !fighter.frame_time);
        assert(fighter.action_data[0] == delay[i] && fighter.action_values[0] == counts[i]);
        assert(fighter.objects->Active().empty());

        // The last particle appears thirty ticks before firing.
        fighter.sequence_time = delay[i] - 30;
        fighter.Update();
        assert(fighter.objects->Active().size() == 1);
        assert(fighter.objects->Active().front()->action == 970);
        fighter.sequence_time = delay[i] - 28;
        fighter.Update();
        assert(fighter.objects->Active().size() == 1);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(fighter.action_data[0] == 180);
        assert(fighter.objects->Active().size() == static_cast<unsigned>(counts[i] + 1));
        assert(fighter.objects->Active().back()->action == 900);
    }
    g_Difficulty = previous;
}

void TestAliceOrbit() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    for (int level = 0; level <= 4; ++level) {
        fighter.skill_levels[8] = static_cast<char>(level);
        fighter.SetAction(510);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const unsigned count = 4 + level / 2;
        assert(fighter.objects->Active().size() == count);
        const CharacterObject& first = *fighter.objects->Active().front();
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(first.action == 812 && first.parameters[0] == 0 && first.layer == 1);
        assert(last.parameters[0] == (count - 1) * 360.0f / count && last.layer == -1);
        fighter.objects->ClearObjects();
    }
}

void TestAliceStock() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.spirit = 1000;
    for (int i = 1; i <= 4; ++i) {
        fighter.SetAction(568);
        BeforeNextFrame(fighter, 8);
        fighter.Update();
        const int stored = i < 3 ? i : 3;
        assert(fighter.doll_counts[Alice::kStored] == stored);
        assert(fighter.spirit == 1000 - 200 * i);
        assert(fighter.objects->Active().size() == static_cast<unsigned>(i));
        const CharacterObject& doll = *fighter.objects->Active().back();
        assert(doll.action == 830 && doll.parameters[2] == stored);
        assert(doll.layer == -1 && doll.position.y == fighter.position.y + 120);
    }
}

void TestDollMarch() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.auxiliary_textures.assign(4, 0);
    for (int air = 0; air < 2; ++air) {
        fighter.SetAction(air ? 660 : 610);
        fighter.direction = air ? -1 : 1;
        fighter.SetSequence(air ? 2 : 1);
        SeedRandom(5489);
        fighter.Update();
        assert(fighter.action_data[0] == 1 && fighter.objects->Active().size() == 1);
        const CharacterObject& first = *fighter.objects->Active().front();
        assert(first.action == 860 && first.parameters[0] == 20 && first.parameters[1] == 100);
        assert(first.position.x == fighter.position.x + 20 * fighter.direction);
        assert(first.position.y == fighter.position.y + 100);
        fighter.sequence_time = 4;
        fighter.Update();
        assert(fighter.action_data[0] == 1 && fighter.sequence_time == 5);
        fighter.Update();
        assert(fighter.action_data[0] == 2 && fighter.objects->Active().size() == 2);
        const CharacterObject& next = *fighter.objects->Active().back();
        const unsigned after = RandomU32();
        SeedRandom(5489);
        RandomU32();
        RandomU32();
        assert(first.layer == (RandomRange(100) <= 50 ? 1 : -1));
        assert(next.parameters[0] == RandomU32() % 110 - 60.0f);
        assert(next.parameters[1] == RandomU32() % 170 + 10.0f);
        assert(next.layer == (RandomRange(100) <= 50 ? 1 : -1));
        assert(RandomU32() == after);

        // The final doll is created before the timeout changes sequence.
        fighter.sequence_time = air ? 100 : 120;
        fighter.Update();
        assert(fighter.sequence == (air ? 3 : 2) && fighter.sequence_time == 0);
        assert(fighter.action_data[0] == 3 && fighter.objects->Active().size() == 3);
        fighter.objects->ClearObjects();
    }
    g_BackgroundManager = 0;
}

void TestFinalDoll() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.auxiliary_textures.assign(4, 0);
    fighter.SetAction(611);
    fighter.SetSequence(1);
    fighter.action_data[0] = 29;
    // The interval test is applied after advancing the animation.
    fighter.sequence_time = 89;
    fighter.Update();
    assert(fighter.objects->Active().size() == 1 && fighter.action_data[0] == 30);
    const CharacterObject& regular = *fighter.objects->Active().back();
    assert(regular.action == 861 && regular.parameters[2] == 9);
    fighter.sequence_time = 92;
    fighter.Update();
    assert(fighter.objects->Active().size() == 2 && fighter.action_data[0] == 31);
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(last.action == 861 && last.parameters[2] == 0);
    fighter.sequence_time = 149;
    fighter.Update();
    assert(fighter.objects->Active().size() == 2 && fighter.action_data[0] == 31);
    assert(fighter.sequence == 2 && !fighter.sequence_time);
    g_BackgroundManager = 0;
}

void TestAliceGuard() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    fighter.hit_stop = 1;
    const short actions[] = {150, 153, 154, 157, 158};
    const int height[] = {110, 110, 60, 60, 100};
    for (int i = 0; i < 5; ++i) {
        fighter.action = actions[i];
        fighter.guard_effect_active = 0;
        fighter.direction = i % 2 ? 1 : -1;
        fighter.Update();
        fighter.Update();
        assert(fighter.objects->Active().size() == 1);
        const CharacterObject& doll = *fighter.objects->Active().front();
        assert(doll.action == 998 && doll.layer == 1);
        assert(doll.position.y == fighter.position.y + height[i]);
        assert(doll.position.x == fighter.position.x + fighter.direction * 60);
        fighter.objects->ClearObjects();
    }

    fighter.action = 159;
    fighter.guard_effect_active = 0;
    fighter.Update();
    assert(fighter.objects->Active().empty());
}

void TestAliceBreak() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.hit_stop = 1;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.hand.resize(1);
    fighter.cards = 1;
    fighter.hand[0].id = 12;
    fighter.story_armor_state = 1;
    fighter.accumulated_damage = 0;
    fighter.attack_frame->unknown_a0[2] = 0;
    fighter.Update();
    assert(fighter.defense_scale == 0.5f && fighter.damage_accumulation_scale == 2);
    assert(fighter.guard_lock == 2 && !fighter.stagger_scale);

    fighter.hand[0].id = 11;
    fighter.attack_frame->unknown_a0[2] = 2;
    fighter.Update();
    assert(fighter.defense_scale == 0.25f && fighter.damage_accumulation_scale == 6);
    assert(fighter.story_armor_icon == 3);
    fighter.attack_frame->unknown_a0[2] = 0;
    fighter.accumulated_damage = fighter.max_hp;
    fighter.Update();
    effects.Check(fighter, 53, fighter.position.x, fighter.position.y + 100, 1);
    assert(fighter.story_armor_state == 2 && fighter.break_time == 299);
    assert(fighter.break_duration == 300 && fighter.recovery_delay == 6000);
    assert(fighter.stagger_scale == 1 && fighter.defense_scale == 1);
    fighter.break_time = 1;
    fighter.Update();
    assert(!fighter.accumulated_damage && !fighter.guard_lock && !fighter.recovery_delay);
    assert(fighter.story_armor_state == 1 && !fighter.break_time);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 1201);
}

void TestAliceUpdate() {
#ifndef TH123_MATCH_RETAIL_LAYOUT
    TestDollAim();
#endif
    TestAliceTicks();
    TestBarrageCounts();
    TestAliceStoryVolley();
    TestAliceOrbit();
    TestAliceStock();
    TestDollMarch();
    TestFinalDoll();
    TestAliceGuard();
    TestAliceBreak();
}

} // namespace
