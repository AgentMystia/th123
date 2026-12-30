#pragma once

#include "core/random.h"

namespace {

void TestNamazuHitMotion() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.airborne = false;
    fighter.SetMask(995);
    fighter.SetAction(70);
    fighter.speed.x = -5.1f;
    fighter.speed.y = -9.7f;
    fighter.shadow = false;
    fighter.hit_stop = 1;
    fighter.Update();
    // A hit clears the dive mask before the hit-stop check.
    assert(!fighter.mask && !fighter.shadow && !fighter.sequence_time);
    assert(!fighter.center_x && fighter.center_y == 90);
    fighter.hit_stop = 0;
    fighter.Update();
    assert(fighter.shadow && fighter.action == 96);
    assert(fighter.action_values[0] == -5 && fighter.action_values[1] == -10);
    assert(!fighter.speed.x && !fighter.speed.y && g_Camera.shake_amplitude == 10);
    assert(fighter.objects->Active().size() == 15);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == -1 && fighter.speed.y == 2 && fighter.gravity.y == 0.2f);
    fighter.speed.y = 0;
    fighter.Update();
    assert(fighter.action == Character::kLastDown && fighter.sequence == 1);
    assert(g_Camera.shake_amplitude == 2);

    fighter.SetAction(50);
    fighter.speed.y = -1;
    fighter.Update();
    assert(fighter.action == Character::kLand && !fighter.speed.x && !fighter.speed.y);
    assert(fighter.objects->Active().size() == 30);
    fighter.SetAction(Character::kJump);
    fighter.story_jump_speed.x = -7;
    fighter.story_jump_speed.y = 11;
    fighter.story_jump_gravity = 0.3f;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.speed.x == -7 && fighter.speed.y == 11 && fighter.gravity.y == 0.3f);
}

void TestNamazuButterflies() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 500;
    fighter.direction = 1;
    const int levels[] = {0, 1, 3, 4};
    for (int action = 500; action < 504; ++action) {
        for (int n = 0; n < 4; ++n) {
            fighter.position.y = action < 502 ? 0.0f : 100.0f;
            fighter.SetAction(action);
            fighter.skill_levels[0] = static_cast<char>(levels[n]);
            fighter.spirit = 1000;
            fighter.recharge_delay = 0;
            const size_t start = fighter.objects->Active().size();
            BeforeNextFrame(fighter, 4);
            fighter.Update();
            const int count = n == 0 ? 4 : (n == 3 ? 6 : 5);
            assert(fighter.objects->Active().size() == start + count);
            assert(fighter.spirit == 800 && fighter.recharge_delay == 120);
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            for (int i = count - 1; i >= 0; --i) {
                const CharacterObject& shot = **it++;
                assert(shot.action == 810 && shot.position.x == 538);
                assert(shot.position.y == fighter.position.y + 177);
                assert(shot.parameters[0] == (action % 2 ? -110 : -20) - i * 10);
                assert(shot.parameters[1] == 6 && shot.parameters[2] == 12);
            }
        }
    }
    fighter.SetAction(502);
    fighter.SetFrame(10);
    fighter.position.y = -1;
    fighter.speed.y = -4;
    fighter.Update();
    assert(!fighter.sequence);
    fighter.SetFrame(11);
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.position.y && !fighter.speed.y);
}

void TestNamazuPairs() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(5, 0);
    for (int air = 0; air < 2; ++air) {
        fighter.position.x = 600;
        fighter.position.y = air ? 300.0f : 0.0f;
        fighter.direction = air ? -1 : 1;
        fighter.SetAction(607 + 50 * air);
        fighter.SetSequence(1);
        const size_t start = fighter.objects->Active().size();
        for (int step = 0; step < 4; ++step) {
            fighter.sequence_time = step * 15;
            const unsigned seed = step * 2 + air;
            SeedRandom(seed);
            const float distance = RandomRange(125) + 50.0f;
            const float angle = 5.0f - RandomRange(10);
            const unsigned next = RandomU32();
            SeedRandom(seed);
            fighter.Update();
            assert(RandomU32() == next && fighter.action_data[0] == step + 1);
            assert(fighter.objects->Active().size() == start + 2 * (step + 1));
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            const CharacterObject& right = **it++;
            const CharacterObject& left = **it;
            assert(left.action == 857 && right.action == 857);
            assert(left.layer == -1 && right.layer == 1);
            assert(left.position.x == 600 + fighter.direction * distance);
            assert(right.position.x == 600 - fighter.direction * distance);
            assert(left.position.y == 100 + step * 60 + air * 300);
            assert(right.position.y == left.position.y);
            assert(left.parameters[0] == angle && right.parameters[0] == angle);
            assert(left.parameters[1] == 35 && left.parameters[2] == 12);
        }
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.objects->Active().size() == start + 8);
    }
    g_BackgroundManager = 0;
}

void TestNamazuSlam() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.direction = 1;
    fighter.position.x = 500;
    const int wait[] = {120, 90, 90, 60};
    const int shards[] = {0, 3, 10, 20};
    const int diving[] = {4, 4, 7, 9};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.position.y = 0;
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == 1 && fighter.action_data[0] == wait[level]);
        assert(fighter.action_values[0] == shards[level]);
        fighter.sequence_time = wait[level] - 30;
        size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 1);
        assert(fighter.objects->Active().back()->action == 970);
        fighter.sequence_time = wait[level] - 28;
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 1);
        fighter.sequence_time = wait[level];
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(fighter.speed.y == 15 && fighter.speed.x >= 12.5f);
        fighter.sequence_time = wait[level];
        fighter.Update();
        assert(fighter.sequence == diving[level] && fighter.speed.y == -25);
        assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
        start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.sequence == diving[level] + 1 && !fighter.sequence_time);
        assert(fighter.objects->Active().size() == start + 34 + shards[level]);
        assert(fighter.objects->Active().back()->action == 900);
        assert(!fighter.speed.x && !fighter.speed.y && g_Camera.shake_amplitude == 10);
    }
}

void TestNamazuDive() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    g_Difficulty = 2;
    fighter.position.x = 630;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.SetAction(720);
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    assert(!fighter.clamp_vertical && !fighter.clamp_horizontal);
    assert(fighter.speed.x == 6 && fighter.speed.y == 7.5f);
    fighter.position.y = 10;
    fighter.speed.y = 0;
    fighter.Update();
    assert(fighter.mask && fighter.mask->position.x == 630 && !fighter.mask->position.y);
    assert(fighter.mask->scale.x == 20 && fighter.mask->scale.y == 20);
    assert(fighter.action_data[0] == 1 && fighter.shadow);
    fighter.position.y = -1;
    fighter.Update();
    assert(!fighter.shadow && fighter.strike_immunity == 180 && fighter.projectile_immunity == 180);
    assert(fighter.action_data[0] == 2 && fighter.objects->Active().back()->action == 910);
    fighter.position.y = -320;
    SeedRandom(23);
    const short dive = static_cast<short>(RandomRange(3));
    SeedRandom(23);
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.position.y && !fighter.sequence_time);
    assert(fighter.action_data[0] == 90 && fighter.action_data[1] == 50);
    assert(fighter.action_data[2] == 210 && fighter.action_data[3] == dive);

    fighter.action_data[1] = 1;
    fighter.action_data[3] = 0;
    fighter.Update();
    assert(fighter.sequence == 5 && fighter.action_data[0] == 2);
    assert(fighter.action_data[1] == 10 && fighter.action_data[3] == 50);
    fighter.SetSequence(6);
    fighter.sequence_time = 1;
    const size_t start = fighter.objects->Active().size();
    fighter.Update();
    assert(fighter.objects->Active().size() == start + 10 && fighter.action_data[0] == 1);
    assert(fighter.action_data[2] == 179);
    fighter.SetSequence(4);
    fighter.action_data[1] = 1;
    fighter.action_data[3] = 1;
    fighter.Update();
    assert(fighter.sequence == 9 && fighter.position.y == -340 && fighter.mask);
    fighter.action_data[0] = 0;
    fighter.action_data[3] = fighter.action_data[2] - 1;
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.mask && !fighter.position.y);
    fighter.action_data[1] = 1;
    fighter.action_data[3] = 2;
    fighter.Update();
    assert(fighter.sequence == 8 && fighter.collision_limit == 1);
    assert(fighter.action_data[0] == 1 && fighter.action_data[2] == 60);
    fighter.SetFrame(9);
    fighter.action_data[3] = 60;
    fighter.Update();
    assert(fighter.sequence == 8 && !fighter.action_data[0] && !fighter.action_data[3]);
    fighter.SetFrame(9);
    fighter.action_data[3] = 60;
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.position.y && fighter.speed.x == 6);
}

void TestNamazuStoryScatter() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.y = 0;
    const int wall_count[] = {10, 20, 30, 40};
    const int slam_count[] = {15, 25, 40, 50};
    const int bursts[] = {0, 6, 8, 10};
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.position.x = level % 2 ? 40.0f : 1240.0f;
        fighter.direction = level % 2 ? -1 : 1;
        fighter.SetAction(730);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        fighter.SetSequence(3);
        size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.sequence == 4 && fighter.speed.x == -3 && fighter.speed.y == 10);
        assert(fighter.objects->Active().size() == start + wall_count[level]);
        assert(fighter.objects->Active().back()->action == 920);
        fighter.speed.y = -4.8f;
        fighter.Update();
        assert(fighter.sequence == 5 && !fighter.speed.x && !fighter.speed.y);
        assert(fighter.action_values[0] == -3 && fighter.action_values[1] == -5);
        BeforeNextSequence(fighter, 6);
        fighter.Update();
        assert(fighter.speed.x == -0.6f && fighter.speed.y == 1);

        fighter.position.x = 600;
        fighter.SetAction(731);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(fighter.speed.y == 45 && fighter.gravity.y == 1);
        fighter.speed.y = 0;
        fighter.Update();
        assert(fighter.sequence == 4);
        start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.sequence == 5 && !fighter.speed.y);
        assert(fighter.objects->Active().size() == start + 22 + slam_count[level]);
        assert(fighter.objects->Active().back()->action == 920);

        fighter.SetAction(740);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        fighter.SetSequence(3);
        start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 1);
        const CharacterObject& orb = *fighter.objects->Active().back();
        assert(orb.action == 930 && orb.parameters[1] == 7.5f && orb.parameters[2] == 6);
        assert(orb.parameters[3] == fighter.action_values[1]);
        fighter.sequence_time = fighter.action_data[1];
        fighter.Update();
        assert(fighter.sequence == 5);
        // The last even tick emits a gathering particle before the radial burst.
        assert(fighter.objects->Active().size() == start + 2 + bursts[level]);
        const CharacterObject& last = *fighter.objects->Active().back();
        if (level) {
            assert(last.action == 930 && last.parameters[1] == 17.5f && last.parameters[2] == 4);
        } else {
            assert(last.action == 970);
        }
    }
}

void TestNamazuFinalCard() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Namazu target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    target.position.x = 400;
    fighter.max_hp = 1000;
    fighter.story_countdown = 11;
    g_Difficulty = 3;
    for (int step = 0; step < 2; ++step) {
        const short action = 750 + step * 2;
        const short threshold = step ? 330 : 660;
        fighter.SetAction(action);
        fighter.hp = threshold + 1;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action == action && fighter.speed.y >= 10);
        fighter.hp = threshold;
        BeforeNextSequence(fighter, 1);
        // Tick 79 advances into the jump without one more even-tick gather.
        fighter.sequence_time = 79;
        const size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.action == action + 2 && fighter.sequence == 1);
        assert(fighter.objects->Active().size() == start + 21);
        std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
        for (int i = 0; i < 20; ++i, ++it) {
            assert((*it)->action == 971);
            const float speed = (*it)->parameters[1];
            assert(speed >= (step ? 20 : 15) && speed <= (step ? 25 : 20));
        }
        assert((*it)->action == 944 && (*it)->parameters[2] == step);
    }
    for (int phase = 0; phase < 3; ++phase) {
        const short action = 750 + 2 * phase;
        fighter.story_countdown = 11;
        fighter.SetAction(action);
        BeforeNextSequence(fighter, 16);
        fighter.Update();
        assert(fighter.action == action + 1);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[0] == 90 && fighter.action_data[2] == 400);
        fighter.sequence_time = 90;
        fighter.direction = 1;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.direction == (phase == 2 ? -1 : 1));
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(g_Camera.shake_amplitude == 15);
        const size_t start = fighter.objects->Active().size();
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 3);
        assert(fighter.action_values[2] == 29 && g_Camera.shake_amplitude == 3);
        std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
        assert((*it)->action == 971);
        ++it;
        assert((*it)->action == 971);
        ++it;
        assert((*it)->action == 940 + phase && (*it)->parameters[0] == -90);
        fighter.story_countdown = 10;
        BeforeNextSequence(fighter, 16);
        fighter.Update();
        assert(fighter.action == 756);
        assert(fighter.objects->Active().size() == start + (phase == 2 ? 3 : 4));
    }
    fighter.SetSequence(1);
    fighter.story_countdown = 0;
    fighter.story_card_captured = true;
    fighter.Update();
    assert(!fighter.story_card_captured && fighter.sequence == 2);
    target.round_score = 3;
    target.hp = 1000;
    allow_stage_track_fade = true;
    const int fades = stage_track_fade_calls;
    const size_t start = fighter.objects->Active().size();
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    allow_stage_track_fade = false;
    assert(stage_track_fade_calls == fades + 1);
    assert(stage_track_fade_duration == 3000 && !stage_track_fade_percent);
    assert(target.action == 77 && !target.hp && !target.round_score && target.knocked_out == 3);
    assert(target.knockback.x == 2 && target.knockback.y == 80 && target.recovery_delay == 6000);
    assert(fighter.objects->Active().size() == start + 50);
    assert(fighter.objects->Active().back()->action == 943);
    fighter.Update();
    assert(target.hit_stop == 10 && g_Camera.shake_amplitude == 30);
    assert(fighter.objects->Active().size() == start + 70);
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
// Direct entry into a later sequence bypasses its difficulty-dependent setup.
void TestNamazuMissingIntervals() {
    Setup setup(kNamazu);
    Namazu fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.SetAction(720);
    fighter.SetSequence(6);
    fighter.sequence_time = 1;
    fighter.action_data[0] = 2;
    fighter.action_data[1] = 5;
    fighter.action_data[2] = 20;
    fighter.action_data[3] = 0;
    fighter.Update();
    assert(fighter.action_data[0] == 2 && fighter.action_data[2] == 19);
    assert(fighter.objects->Active().empty());

    fighter.SetAction(730);
    fighter.SetSequence(3);
    fighter.position.x = 1240;
    fighter.direction = 1;
    fighter.action_values[2] = 10;
    fighter.action_data[3] = 0;
    fighter.Update();
    assert(fighter.sequence == 4 && fighter.objects->Active().empty());

    fighter.SetAction(740);
    fighter.SetSequence(3);
    fighter.action_data[1] = 300;
    fighter.action_data[2] = 0;
    fighter.action_values[0] = 8;
    fighter.Update();
    assert(fighter.sequence_time == 1 && fighter.objects->Active().empty());

    fighter.SetAction(751);
    fighter.SetSequence(3);
    fighter.action_data[1] = 300;
    fighter.action_data[2] = -1;
    fighter.action_values[2] = 10;
    fighter.Update();
    assert(fighter.sequence_time == 1 && fighter.action_values[2] == 10);
    assert(fighter.objects->Active().empty());
}
#endif

void TestNamazuUpdate() {
    const int difficulty = g_Difficulty;
    TestNamazuHitMotion();
    TestNamazuButterflies();
    TestNamazuPairs();
    TestNamazuSlam();
    TestNamazuDive();
    TestNamazuStoryScatter();
    TestNamazuFinalCard();
#ifndef TH123_MATCH_RETAIL_LAYOUT
    TestNamazuMissingIntervals();
#endif
    g_Difficulty = difficulty;
}

} // namespace
