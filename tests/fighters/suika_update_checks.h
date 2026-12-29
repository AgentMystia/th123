#pragma once

#include "core/random.h"

namespace {

void PrepareSuika(Suika& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(8, 0);
    fighter.direction = 1;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.spirit = 1000;
    fighter.max_spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.recharge_delay = 0;
    fighter.hp = 8000;
    fighter.weather = Character::kNoWeather;
}

void TestSuikaTimers() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    Suika target(&setup);
    PrepareSuika(fighter);
    PrepareSuika(target);
    fighter.opponent = &target;
    fighter.hit_stop = 1;
    fighter.spirit_drain_time = 3;
    fighter.giant_time = 4;
    fighter.mist_active = true;
    fighter.defense_scale = 1;
    fighter.Update();
    assert(!fighter.frame_time && fighter.spirit_drain_time == 2 && fighter.giant_time == 3);
    assert(!fighter.mist_active && fighter.defense_scale == 0.5f);
    assert(target.spirit == 998 && target.recharge_delay == 30);

    // An interrupted drain still takes the final two points this tick.
    fighter.hit_stop = 0;
    target.time_stop = 1;
    target.hp = 0;
    fighter.Update();
    assert(!fighter.spirit_drain_time && !fighter.giant_time && !fighter.frame_time);
    assert(target.spirit == 996);
    fighter.SetAction(501);
    fighter.skill_levels[0] = 3;
    fighter.accumulated_damage = 499;
    fighter.stagger_scale = 1;
    fighter.Update();
    assert(fighter.stagger_scale == 0);
    fighter.accumulated_damage = 500;
    fighter.stagger_scale = 1;
    fighter.Update();
    assert(fighter.stagger_scale == 1);
}

void TestSuikaShots() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    Suika target(&setup);
    PrepareSuika(fighter);
    PrepareSuika(target);
    fighter.opponent = &target;
    target.position.x = 480;
    target.position.y = 500;
    fighter.SetAction(401);
    fighter.direction = -1;
    fighter.SetSequence(1);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.recharge_delay == 45 && fighter.card_gauge == 30);
    assert(fighter.objects->Active().size() == 3);
    const CharacterObject& aim = *fighter.objects->Active().front();
    assert(aim.action == 800 && aim.position.x == 555 && aim.position.y == 100);
    assert(aim.parameters[0] == -20 && aim.parameters[1] == 30 && aim.parameters[2] == 3);
    assert(fighter.objects->Active().back()->parameters[0] == -30);
    fighter.SetAction(540);
    fighter.skill_levels[2] = 3;
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.objects->Active().size() == 12 && fighter.card_gauge == 80);
    const CharacterObject& clone = *fighter.objects->Active().back();
    assert(clone.action == 812 && clone.position.x == 597 && clone.position.y == 116);
    assert(clone.parameters[0] >= 5 && clone.parameters[0] <= 10);
    assert(clone.parameters[1] >= -7 && clone.parameters[1] <= 7 && !clone.parameters[2]);
}

void TestSuikaSmash() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    EffectTrace effects;
    fighter.SetAction(500);
    fighter.skill_levels[0] = 4;
    fighter.SetSequence(1);
    fighter.input.buttons[1] = 1;
    fighter.action_data[0] = 30;
    fighter.Update();
    assert(fighter.action_data[0] == 31 && fighter.action_data[1] == 1);
    effects.Check(fighter, 62, 635, 90, 1);
    fighter.input.buttons[1] = 0;
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.charging);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    effects.Check(fighter, 128, 840, 0, -1);
    const CharacterObject& charged = *fighter.objects->Active().back();
    assert(charged.action == 810 && charged.position.x == 780 && charged.position.y == 70);
    assert(!charged.parameters[0] && charged.parameters[1] == 25 && charged.parameters[3] == 120);
    fighter.SetAction(501);
    fighter.SetSequence(2);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    const CharacterObject& quick = *fighter.objects->Active().back();
    assert(quick.action == 810 && quick.position.x == 720 && quick.position.y == 166);
    assert(quick.parameters[0] == -60 && quick.parameters[1] == 8);
    assert(quick.parameters[2] == 4 && quick.parameters[3] == 35);
    assert(fighter.spirit == 600 && fighter.recharge_delay == 120 && fighter.card_gauge == 100);
}

void TestSuikaDive() {
    const int levels[] = { 1, 2, 4 };
    const int counts[] = { 17, 22, 23 };
    for (int i = 0; i < 3; ++i) {
        Setup setup(kSuika);
        Suika fighter(&setup);
        PrepareSuika(fighter);
        fighter.skill_levels[8] = static_cast<char>(levels[i]);
        fighter.SetAction(510);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.speed.x == 7.5f && fighter.speed.y == 13.5f && fighter.gravity.y == 1.25f);
        assert(fighter.spirit == 800 && fighter.card_gauge == 50);
        fighter.position.y = -1;
        fighter.speed.y = -2;
        fighter.Update();
        assert(!fighter.position.y && !fighter.speed.x && !fighter.speed.y);
        assert(fighter.sequence == 3 + i && !fighter.sequence_time);
        assert(fighter.objects->Active().size() == static_cast<size_t>(counts[i]));
        const CharacterObject& first = *fighter.objects->Active().front();
        assert(first.action == 820 && first.parameters[2] == 1);
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(last.layer == (i == 2 ? -1 : 1));
        assert(last.parameters[2] == (i == 2 ? 2 : 0));
    }
}

void TestSuikaMist() {
    for (int alternate = 0; alternate < 2; ++alternate) {
        Setup setup(kSuika);
        Suika fighter(&setup);
        PrepareSuika(fighter);
        fighter.SetAction(545 + alternate);
        fighter.position.y = 301;
        fighter.skill_levels[6] = 3;
        fighter.input.horizontal = 1;
        fighter.input.vertical = -1;
        fighter.input.buttons[alternate + 1] = 1;
        fighter.SetSequence(1);
        fighter.action_values[1] = 0.75f;
        fighter.action_data[1] = 27;
        fighter.Update();
        assert(fighter.mist_active && fighter.action_data[0] == 1);
        assert(fighter.action_values[4] > 0 && fighter.speed.y == 0);
        assert(fighter.speed.x > 0 && fighter.action_data[1] == 28);
        fighter.input.buttons[alternate + 1] = 0;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.channels.alpha == 255);
        assert(fighter.speed.y == 10 && fighter.gravity.y == 0.5f);
        assert(fighter.action_data[1] == (alternate ? 9 : 11));
        fighter.sequence_time = fighter.action_data[1] - 1;
        fighter.Update();
        assert(fighter.sequence == 3 && !fighter.sequence_time);
    }
}

void TestSuikaGiant() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    fighter.SetAction(605);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.giant_time == 480 && fighter.objects->Active().size() == 9);
    const CharacterObject& first = *fighter.objects->Active().front();
    assert(first.action == 855 && first.layer == -1 && first.position.x == 640);
    assert(!first.parameters[0] && !first.parameters[1] && !first.parameters[2]);
    fighter.Update();
    assert(fighter.scale.x == 1 && fighter.scale.y == 1 && fighter.action_values[0] == 1.5f);
    assert(fighter.giant_time == 480 && fighter.objects->Active().size() == 9);

    fighter.SetSequence(1);
    fighter.input.horizontal = -1;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.direction == -1 && fighter.speed.x == 4);
    BeforeNextFrame(fighter, 3);
    fighter.Update();
    assert(fighter.objects->Active().size() == 15);
    const CharacterObject& step = *fighter.objects->Active().back();
    assert(step.position.x == 570 && step.parameters[1] == 20 && step.parameters[2] == 2);
    fighter.input.horizontal = 0;
    fighter.released[2] = 2;
    fighter.collision = AttackObject::kHitContact;
    fighter.collision_limit = 0;
    fighter.Update();
    assert(fighter.sequence == 9 && fighter.collision_limit == 1 && !fighter.collision);
    assert(fighter.giant_time == 432);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.objects->Active().size() == 24);
    const CharacterObject& shot = *fighter.objects->Active().back();
    assert(shot.position.x == 390 && shot.position.y == 460);
    assert(shot.parameters[0] == -65 && shot.parameters[3] == 180);

    // Releasing a button as the timer expires cannot start another attack.
    fighter.SetSequence(1);
    fighter.giant_time = 1;
    fighter.Update();
    assert(!fighter.giant_time && fighter.sequence == 14);
    fighter.scale.x = 0.34f;
    fighter.Update();
    assert(fighter.frame == 1 && fighter.scale.x == 0.333f && fighter.scale.y == 0.333f);
}

void TestSuikaStory() {
    const int saved = g_Difficulty;
    const int interval[] = { 10, 7, 5, 4 };
    const float maximum[] = { 6, 7, 8, 10 };
    const float angle[] = { 44.2f, 44, 43.75f, 43.5f };
    for (g_Difficulty = 0; g_Difficulty <= 3; ++g_Difficulty) {
        Setup setup(kSuika);
        Suika fighter(&setup);
        Suika target(&setup);
        PrepareSuika(fighter);
        PrepareSuika(target);
        fighter.opponent = &target;
        target.position.x = 1240;
        fighter.SetAction(730);
        BeforeNextSequence(fighter, 4);
        fighter.Update();
        assert(fighter.speed.y == 15 && fighter.gravity.y == 0.5f);
        assert(fighter.speed.x == (g_Difficulty < 2 ? 6 + 2 * g_Difficulty : 10));
        assert(fighter.objects->Active().size() == 8);
        assert(fighter.objects->Active().front()->action == 920);

        fighter.SetAction(740);
        fighter.SetSequence(1);
        fighter.sequence_time = interval[g_Difficulty];
        fighter.action_values[0] = -1;
        fighter.action_values[1] = 15;
        fighter.action_values[2] = 45;
        fighter.collision = AttackObject::kGrazed;
        fighter.Update();
        assert(!fighter.collision && fighter.collision_limit == 1);
        assert(fighter.action_values[1] == maximum[g_Difficulty]);
        assert(fighter.action_values[2] == angle[g_Difficulty]);
        assert(fighter.objects->Active().size() == 9);
        const CharacterObject& mist = *fighter.objects->Active().back();
        assert(mist.action == 930 && !mist.parameters[1] && mist.parameters[2] == 4);
        fighter.SetSequence(3);
        fighter.position.y = 200;
        fighter.speed.y = 8;
        fighter.gravity.y = 0.5f;
        fighter.Update();
        assert(fighter.speed.y == 7);

        fighter.SetAction(751);
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.objects->Active().size() == 12);
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(last.action == 940 && last.layer == -1 && last.parameters[2] == 18);
        fighter.SetSequence(1);
        fighter.action_values[0] = 10;
        target.direction = 1;
        fighter.Update();
        assert(fighter.recoil_x == -3 - g_Difficulty);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int level = -1; level <= 4; level += 5) {
        g_Difficulty = level;
        Setup setup(kSuika);
        Suika fighter(&setup);
        PrepareSuika(fighter);
        fighter.SetAction(740);
        fighter.SetSequence(1);
        fighter.sequence_time = 5;
        fighter.action_values[0] = -1;
        fighter.action_values[2] = 45;
        fighter.Update();
        assert(fighter.action_values[2] == 45 && fighter.objects->Active().empty());
    }
#endif
    g_Difficulty = saved;
}

void TestSuikaThrows() {
    TestBattle battle;
    CBattleManagerBase* previous = g_BattleManager;
    g_BattleManager = &battle;
    Camera camera = g_Camera;
    Setup setup(kSuika);
    Suika fighter(&setup);
    Suika target(&setup);
    EffectTrace effects;
    PrepareSuika(fighter);
    PrepareSuika(target);
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.direction = -1;
    fighter.SetAction(608);
    fighter.weather = Character::kShortenOnCardUse;
    impact.attacker = &fighter;
    impact.target = &target;
    impact.hits = 0;
    fighter.SetSequence(5);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(impact.hits == 1 && impact.base_damage == 625 && impact.rate == 980 && impact.scale);
    assert(target.action == 97 && target.sequence == 3 && target.hit_stop == 20);
    effects.Check(fighter, 3, 545, 10, 1);
    assert(g_Camera.lock_x && g_Camera.lock_y);
    fighter.Update();
    assert(impact.hits == 1);

    fighter.SetSequence(8);
    fighter.weather_immunity = 1;
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(impact.hits == 2 && impact.base_damage == 1000);
    assert(fighter.objects->Active().size() == 10);

    fighter.SetSequence(11);
    fighter.weather_immunity = 0;
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(impact.hits == 3 && impact.base_damage == 6875);
    assert(target.action == 89 && target.hit_stop == 44 && target.direction == 1);
    assert(target.position.x == 580 && target.position.y == 0 && target.rotation.z == 0);
    effects.Check(fighter, 4, 603, 10, 1);
    assert(fighter.objects->Active().size() == 27);
    impact.attacker = 0;
    impact.target = 0;
    g_Camera = camera;
    g_BattleManager = previous;
}

void TestSuikaStance() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    const short transition[] = { Character::kStartCrouch, Character::kStandUp };
    const short finish[] = { Character::kCrouching, Character::kIdle };
    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(transition[i]);
        BeforeNextSequence(fighter, 16);
        --fighter.frame_time;
        fighter.Update();
        assert(fighter.action == transition[i] && fighter.frame == 15);
        fighter.Update();
        assert(fighter.action == finish[i] && !fighter.frame && !fighter.frame_time);
    }
}

void TestSuikaMovement() {
    EffectTrace effects;
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    fighter.horizontal_scale = 1;
    fighter.speed_bonus = 0;
    fighter.SetAction(Character::kDashForward);
    fighter.SetSequence(1);
    fighter.input.vertical = -1;
    fighter.input.horizontal = 0;
    fighter.Update();
    assert(fighter.action == 211);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 3 && fighter.speed.y == 19);
    assert(!fighter.preserve_speed && fighter.gravity.y == 0.75f);
    effects.Check(fighter, 63, 640, 0, 1);
    fighter.position.y = 160;
    fighter.speed.y = -25;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.y == -25.75f);
    fighter.position.y = -1;
    fighter.Update();
    assert(fighter.action == Character::kLand && fighter.position.y == 0 && !fighter.speed.y);

    fighter.SetAction(Character::kDashForward);
    fighter.SetSequence(1);
    fighter.input.horizontal = 1;
    fighter.Update();
    assert(fighter.action == 212);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == 10 && fighter.speed.y == 16 && fighter.gravity.y == 0.7f);

    fighter.position.y = 160;
    fighter.SetAction(Character::kFlight);
    fighter.SetSequence(1);
    fighter.input.buttons[3] = 1;
    fighter.action_values[0] = 12;
    fighter.action_values[1] = 0;
    fighter.Update();
    assert(fighter.action_data[1] == 45 && fighter.action_values[0] == 12);
    assert(fighter.action_values[1] == 0.5f && fighter.rotation.z == -0.5f);
    assert(fighter.spirit == 990 && fighter.recharge_delay == 1);
    fighter.input.buttons[3] = 0;
    fighter.action_data[3] = 9;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.action_data[3] == 10);
    fighter.Update();
    assert(fighter.sequence == 5 && !fighter.sequence_time && !fighter.rotation.z);

    // The homing version clears gravity on this slide. The ordinary one
    // keeps it until a later action changes the acceleration.
    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(i ? 217 : Character::kFlight);
        fighter.position.y = -1;
        fighter.speed.y = -2;
        fighter.gravity.y = 0.75f;
        fighter.Update();
        assert(fighter.action == 215 && !fighter.position.y && !fighter.speed.y);
        assert(fighter.gravity.y == (i ? 0 : 0.75f));
    }
}

// These callbacks belong to a specific sequence. Reaching the same frame
// in another sequence must leave the vertical acceleration and speed alone.
void TestSuikaSequenceGuards() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    fighter.SetAction(309);
    fighter.position.y = 150;
    fighter.SetSequence(1);
    fighter.gravity.y = 0.25f;
    BeforeNextFrame(fighter, 13);
    fighter.Update();
    assert(fighter.frame == 13 && fighter.gravity.y == 0.25f);
    fighter.SetSequence(0);
    BeforeNextFrame(fighter, 13);
    fighter.Update();
    assert(fighter.gravity.y == 0.5f);

    fighter.position.y = 0;
    fighter.SetAction(402);
    fighter.preserve_speed = 0;
    fighter.speed.x = 10;
    fighter.SetFrame(5);
    fighter.Update();
    assert(fighter.speed.x == 10);
    fighter.SetSequence(1);
    fighter.SetFrame(5);
    fighter.Update();
    assert(fighter.speed.x == 9.3f);
}

void TestSuikaFragments() {
    for (int variant = 0; variant < 2; ++variant) {
        Setup setup(kSuika);
        Suika fighter(&setup);
        PrepareSuika(fighter);
        EffectTrace effects;
        fighter.SetAction(525 + variant);
        fighter.direction = -1;
        fighter.skill_levels[5] = 3;
        BeforeNextFrame(fighter, 6);
        fighter.Update();
        effects.Check(fighter, 127, 640, 0, -1);
        assert(fighter.card_gauge == 50 && fighter.spirit == 800);
        const std::list<CharacterObject*>& fragments = fighter.objects->Active();
        assert(fragments.size() == static_cast<size_t>(15 + 2 * variant));
        int index = 0;
        for (std::list<CharacterObject*>::const_iterator it = fragments.begin();
             it != fragments.end(); ++it, ++index) {
            const CharacterObject& item = **it;
            const float* args = item.parameters;
            assert(item.action == 816 && item.position.x == 537 && !item.position.y);
            if (index < 6) {
                assert(args[2] == 2 && args[1] >= 30 && args[1] < 38);
            } else if (index == 6) {
                assert(item.layer == -1 && args[2] == 3);
            } else {
                assert(item.layer == 1 && !args[2] && args[0] >= -99 && args[0] <= -20);
                assert(args[1] >= (variant ? 10 : 7) && args[1] < (variant ? 30 : 25));
            }
        }
    }
}

void TestSuikaStoryWave() {
    const int saved = g_Difficulty;
    const float sizes[] = { 41, 81, 121, 200 };
    for (g_Difficulty = 0; g_Difficulty <= 3; ++g_Difficulty) {
        Setup setup(kSuika);
        Suika fighter(&setup);
        PrepareSuika(fighter);
        EffectTrace effects;
        fighter.SetAction(720);
        fighter.direction = -1;
        BeforeNextFrame(fighter, 7);
        fighter.Update();
        effects.Check(fighter, 127, 640, 0, -1);
        assert(fighter.objects->Active().size() == (g_Difficulty < 2 ? 1u : 2u));
        const CharacterObject& front = *fighter.objects->Active().front();
        assert(front.action == 910 && front.direction == -1 && front.position.x == 540);
        assert(front.parameters[0] == sizes[g_Difficulty]);
        assert(front.parameters[1] == 8 && front.parameters[2] == 9);
        const CharacterObject& back = *fighter.objects->Active().back();
        assert(back.position.x == 540 && back.direction == (g_Difficulty < 2 ? -1 : 1));
    }
    // Unlisted difficulties skip both the two-direction wave and its flash.
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    EffectTrace effects;
    g_Difficulty = 4;
    fighter.SetAction(720);
    BeforeNextFrame(fighter, 7);
    fighter.Update();
    assert(fighter.objects->Active().empty() && !effects.calls);
    g_Difficulty = saved;
}

void TestSuikaRecovery() {
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);

    // On the ground either of the last two impact sequences ends a dive.
    for (int action = 510; action <= 513; ++action) {
        for (int sequence = 4; sequence <= 5; ++sequence) {
            fighter.SetAction(action);
            BeforeNextSequence(fighter, sequence);
            fighter.Update();
            assert(fighter.action == Character::kIdle);
        }
    }

    // In midair a finished sequence passes control to the falling state.
    const short actions[] = { 507, 508, 542, 543, 562 };
    const short sequences[] = { 3, 3, 1, 1, 5 };
    for (int i = 0; i < 5; ++i) {
        fighter.SetAction(actions[i]);
        fighter.position.y = 200;
        BeforeNextSequence(fighter, sequences[i]);
        fighter.Update();
        assert(fighter.action == Character::kFalling && fighter.position.y == 200);
    }
}

void TestSuikaStormDuration() {
    const int saved = g_Difficulty;
    const int durations[] = { 120, 180, 240, 240 };
    Setup setup(kSuika);
    Suika fighter(&setup);
    PrepareSuika(fighter);
    for (g_Difficulty = 0; g_Difficulty < 4; ++g_Difficulty) {
        for (int action = 710; action <= 711; ++action) {
            fighter.SetAction(action);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.objects->Active().back()->action == action + 190);
            fighter.sequence_time = durations[g_Difficulty] - 2;
            fighter.Update();
            assert(fighter.sequence == 1);
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.sequence_time);
        }
    }
    g_Difficulty = saved;
}

void TestSuikaUpdate() {
    BackgroundManager background;
    BackgroundManager* previous = g_BackgroundManager;
    g_BackgroundManager = &background;
    TestSuikaStance();
    TestSuikaMovement();
    TestSuikaTimers();
    TestSuikaSequenceGuards();
    TestSuikaShots();
    TestSuikaSmash();
    TestSuikaDive();
    TestSuikaMist();
    TestSuikaFragments();
    TestSuikaStoryWave();
    TestSuikaRecovery();
    TestSuikaStormDuration();
    TestSuikaGiant();
    TestSuikaStory();
    TestSuikaThrows();
    g_BackgroundManager = previous;
}

} // namespace
