#pragma once

#include "core/random.h"

namespace {

// Rewind the seed before Update. The next word checks whether one draw
// was shared across a whole emission, including both sides of a pair.
struct YuyukoDraw {
    YuyukoDraw(unsigned int seed, unsigned int limit) {
        SeedRandom(seed);
        value = static_cast<float>(RandomRange(limit));
        following = RandomU32();
        SeedRandom(seed);
    }

    void CheckNext() const {
        assert(RandomU32() == following);
    }

    float value;
    unsigned int following;
};

void TestYuyukoFlight() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Yuyuko target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.position.x = 600;
    fighter.direction = 1;
    fighter.opponent = &target;
    target.position.x = 800;
    target.position.y = 0;
    const int bearings[] = { 46, -46, 135, -135 };
    for (int n = 0; n < 4; ++n) {
        fighter.position.y = 200;
        fighter.SetAction(Character::kFlight);
        fighter.action_values[1] = static_cast<float>(bearings[n]);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.sequence == (n < 2 ? 4 : 6));
    }
    for (int tracking = 0; tracking < 2; ++tracking) {
        const int action = tracking ? 217 : Character::kFlight;
        fighter.position.y = 100;
        fighter.SetAction(action);
        fighter.SetSequence(1);
        fighter.weather = Character::kNoWeather;
        fighter.spirit = 1000;
        fighter.action_values[1] = 0;
        fighter.input.horizontal = 1;
        fighter.Update();
        assert(fighter.action_data[1] == 0 && fighter.spirit == 992);
        assert(fighter.recharge_delay == (tracking ? 60 : 1));
        fighter.recharge_delay = 0;
        fighter.weather = Character::kFreeGuardEscape;
        fighter.Update();
        assert(fighter.spirit == 988 && fighter.recharge_delay == 1);
        for (int recovering = 0; recovering < 2; ++recovering) {
            fighter.SetAction(action);
            fighter.SetSequence(recovering ? (tracking ? 5 : 9) : 0);
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.airborne = false;
            fighter.Update();
            assert(fighter.action == (recovering ? Character::kLand : 215));
            assert(fighter.speed.y == 0 && fighter.gravity.y == 0);
        }
    }
}

void TestYuyukoFans() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Yuyuko target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 600;
    fighter.position.y = 0;
    fighter.direction = 1;
    target.position.x = 800;
    target.position.y = 0;
    fighter.hit_stop = 1;
    fighter.state[Yuyuko::kCaptureTimer] = 5;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 90 && !fighter.frame_time);
    assert(fighter.state[Yuyuko::kCaptureTimer] == 4);
    fighter.hit_stop = 0;
    fighter.spirit = 1000;
    fighter.recharge_delay = 0;
    fighter.SetAction(400);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.action_data[0] == 1 && fighter.action_data[2] == 0);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
    for (int tick = 0; tick < 9; ++tick) {
        fighter.Update();
    }
    assert(fighter.objects->Active().empty());
    fighter.Update();
    assert(fighter.objects->Active().size() == 6);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(first.action == 800 && first.position.x == 660 && first.position.y == 160);
    assert(first.parameters[0] == -30 && first.parameters[1] == 1 && first.parameters[2] == 0);
    assert(last.parameters[0] == 30 && last.parameters[2] == 16);

    fighter.input.buttons[1] = 1;
    fighter.SetAction(401);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.sequence == 1 && !fighter.action_data[0]);
    effects.Check(fighter, 62, 600, 150, 1);
    target.position.y = 400;
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.action_data[2] == -20);
    for (int tick = 0; tick < 10; ++tick) {
        fighter.Update();
    }
    assert(fighter.objects->Active().size() == 11 && fighter.spirit == 600);
    assert(fighter.objects->Active().back()->parameters[0] == 0);

    // The charged fan also clamps positive angles when firing down a slope.
    const float previous_height = g_GroundHeight[600];
    g_GroundHeight[600] = 400;
    target.position.y = 0;
    fighter.position.y = 400;
    fighter.SetAction(400);
    fighter.SetSequence(1);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.action_data[2] == 20 && fighter.action_data[0] == 1);
    assert(fighter.spirit == 400);
    g_GroundHeight[600] = previous_height;
}

// Exercise the last permitted wave, then the next ten-tick boundary.
// Only a charged 400 has a fourth wave. The extra sprite follows index 4.
void TestYuyukoFanWaves() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    fighter.position.x = 900;
    fighter.position.y = 0;
    fighter.direction = -1;
    for (int action = 400; action <= 401; ++action) {
        for (int charged = 0; charged <= 1; ++charged) {
            const int waves = action == 400 && charged ? 4 : 3;
            const int spacing = 5 * ((charged ? 2 : 3) + waves - 1);
            fighter.SetAction(action);
            fighter.SetSequence(charged);
            fighter.action_data[0] = 10 * waves;
            fighter.action_data[1] = waves - 1;
            fighter.action_data[2] = -13;
            const size_t start = fighter.objects->Active().size();
            fighter.Update();
            const size_t end = start + (action == 400 ? 6 : 5);
            assert(fighter.objects->Active().size() == end);
            assert(fighter.action_data[1] == waves);
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            if (action == 400) {
                assert((*it)->parameters[0] == -13 + spacing * 2);
                assert((*it)->parameters[2] == waves - 1 + 16);
                ++it;
            }
            for (int shot = 2; shot >= -2; --shot, ++it) {
                assert((*it)->parameters[0] == -13 + shot * spacing);
                assert((*it)->parameters[2] == waves - 1);
                assert((*it)->position.x == 840 && (*it)->direction == -1);
            }
            fighter.action_data[0] = 10 * (waves + 1);
            fighter.Update();
            assert(fighter.objects->Active().size() == end);
        }
    }
}

void TestYuyukoAirFans() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Yuyuko target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    fighter.position.x = 600;
    fighter.direction = -1;
    target.position.x = 400;
    target.position.y = 300;
    for (int action = 404; action <= 406; action += 2) {
        for (int charged = 0; charged <= 1; ++charged) {
            fighter.spirit = 1000;
            fighter.position.y = 300;
            fighter.input.buttons[1] = charged;
            fighter.SetAction(action);
            if (charged) {
                BeforeNextFrame(fighter, 5);
                fighter.Update();
                assert(fighter.sequence == 1 && !fighter.action_data[0]);
                effects.Check(fighter, 62, 600, 450, 1);
            }
            BeforeNextFrame(fighter, charged ? 2 : 6);
            fighter.Update();
            assert(fighter.action_data[0] == 1 && fighter.action_data[2] == 0);
            assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
            const size_t start = fighter.objects->Active().size();
            for (int tick = 0; tick < 10; ++tick) {
                fighter.Update();
            }
            assert(fighter.objects->Active().size() == start + 6);
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            const int spread = charged ? 2 : 3;
            assert((*it)->parameters[0] == 10 * spread && (*it)->parameters[2] == 16);
            for (int i = 2; i >= -2; --i) {
                ++it;
                const CharacterObject& shot = **it;
                assert(shot.action == 800 && shot.position.x == 540 && shot.position.y == 460);
                assert(shot.parameters[0] == i * 5 * spread && shot.parameters[2] == 0);
            }
            BeforeNextFrame(fighter, charged ? 12 : 14);
            fighter.Update();
            assert(fighter.gravity.y == 0.6f);
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.airborne = false;
            fighter.air_moves = 1;
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.air_moves && fighter.speed.y == 0);
            assert(!fighter.action_data[0]);
        }
    }
}

void TestYuyukoBoundaries() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 600;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.SetAction(408);
    fighter.preserve_speed = true;
    fighter.Update();
    assert(fighter.preserve_speed && fighter.speed.x == 14);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(!fighter.preserve_speed);

    // The first landing in 709 shares the position reset but omits sound 30.
    fighter.SetAction(709);
    fighter.position.y = 2;
    fighter.speed.y = -2;
    fighter.gravity.y = 0.5f;
    const int sounds = capture.sound_count;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.position.y == 0 && fighter.speed.y == 0);
    assert(capture.sound_count == sounds);

    // A value outside the four story levels bypasses both emission and the
    // 210-frame cutoff. Exercise the switch default without loading a replay.
    const int previous = g_Difficulty;
    fighter.SetAction(720);
    fighter.SetSequence(1);
    fighter.sequence_time = 210;
    const size_t initial = fighter.objects->Active().size();
    g_Difficulty = 4;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.sequence_time == 211);
    assert(fighter.objects->Active().size() == initial);
    g_Difficulty = 0;
    fighter.Update();
    assert(fighter.sequence == 2);
    g_Difficulty = previous;
}

void TestYuyukoArcs() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    for (int charged = 0; charged < 2; ++charged) {
        fighter.SetAction(410);
        fighter.SetSequence(charged);
        BeforeNextFrame(fighter, charged ? 3 : 7);
        fighter.Update();
        const int duration = charged ? 3 : 5;
        const int count = charged ? 10 : 6;
        const int angle = charged ? -125 : -135;
        const size_t initial = fighter.objects->Active().size();
        for (int n = 0; n < count * duration; ++n) {
            fighter.Update();
            const int arc = n / duration;
            assert(fighter.objects->Active().size() == initial + 2 * (arc + 1));
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            const CharacterObject& blank = **it++;
            const CharacterObject& shot = **it;
            assert(shot.action == 801 && blank.action == 801);
            assert(shot.parameters[0] == angle - arc * 10 && shot.parameters[1] == 8);
            assert(shot.parameters[2] == 1 && !blank.parameters[2]);
            assert(!blank.parameters[0] && !blank.parameters[1]);
        }
        fighter.Update();
        assert(fighter.objects->Active().size() == initial + 2 * count);
    }
}

void TestYuyukoPetals() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 640;
    fighter.direction = -1;
    const int x[2][5] = { { 45, 58, 5, -64, -90 }, { 80, 95, 20, -80, -110 } };
    const int y[2][5] = { { 26, 217, 266, 234, 132 }, { 40, 230, 290, 250, 160 } };
    for (int pass = 0; pass < 3; ++pass) {
        const int air = pass == 2;
        fighter.position.y = air ? 100 : 0;
        fighter.skill_levels[7] = pass ? 3 : 2;
        fighter.SetAction(565 + pass);
        const size_t initial = fighter.objects->Active().size();
        for (int n = 0; n < 5; ++n) {
            BeforeNextFrame(fighter, 2 + n);
            YuyukoDraw angle(pass * 5 + n, 360);
            fighter.Update();
            angle.CheckNext();
            assert(fighter.objects->Active().size() == initial + n + 1);
            const CharacterObject& last = *fighter.objects->Active().back();
            assert(last.action == 826 && last.position.x == 640 - x[air][n]);
            assert(last.position.y == air * 100 + y[air][n]);
            assert(last.parameters[0] == angle.value);
            assert(!last.parameters[1] && last.parameters[2] == (pass == 1 ? 5 : 0));
        }
    }
}

void TestYuyukoSkillShots() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.direction = -1;
    fighter.position.x = 740;
    const int levels[] = { 0, 1, 3, 4 };
    const int count[] = { 4, 5, 5, 6 };
    const int pose[] = { 1, 2, 3, 3 };
    for (int variant = 0; variant < 4; ++variant) {
        const bool air = variant >= 2;
        const bool high = (variant & 1) != 0;
        fighter.position.y = air ? 270 : 0;
        fighter.skill_levels[0] = levels[variant];
        fighter.SetAction(500 + variant);
        fighter.spirit = 1000;
        size_t start = fighter.objects->Active().size();
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        assert(fighter.objects->Active().size() == start + count[variant]);
        assert(fighter.spirit == 800 && fighter.skill_index == 0);
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(last.action == 810 && last.position.x == 702);
        assert(last.position.y == fighter.position.y + 177);
        assert(last.parameters[0] == (high ? -110 : -20) - 10 * (count[variant] - 1));
        assert(last.parameters[1] == 6 && last.parameters[2] == 12);
        assert(last.parameters[3] == ((count[variant] - 1) & 3));

        start = fighter.objects->Active().size();
        fighter.SetAction(505 + variant);
        BeforeNextFrame(fighter, 4);
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 1);
        assert(fighter.spirit == 600 && fighter.skill_index == 4);
        const CharacterObject& fan = *fighter.objects->Active().back();
        assert(fan.action == 811 && fan.parameters[0] == (high ? -45 : -60));
        assert(fan.parameters[1] == 20 && fan.parameters[2] == 12);

        start = fighter.objects->Active().size();
        fighter.skill_levels[1] = levels[variant];
        fighter.SetAction(520 + variant);
        BeforeNextFrame(fighter, 6);
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 6);
        assert(fighter.spirit == 400 && fighter.skill_index == 1);
        std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
        const int step = high ? 8 : 5;
        for (int n = 2; n >= -2; --n, ++it) {
            assert((*it)->action == 815 && (*it)->parameters[0] == n * step);
            assert((*it)->parameters[2] == pose[variant]);
        }
        assert((*it)->action == 815 && !(*it)->parameters[2]);
        if (air) {
            BeforeNextFrame(fighter, 11);
            fighter.position.y = 0;
            fighter.speed.y = -1;
            fighter.airborne = false;
            fighter.Update();
            assert(fighter.sequence == 2 && fighter.speed.y == 0);
        }
    }
}

void TestYuyukoCapture() {
    TestBattle battle;
    g_BattleManager = &battle;
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Yuyuko target(&setup);
    Prepare(fighter);
    Prepare(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.position.x = 520;
    fighter.position.y = 300;
    fighter.direction = 1;
    fighter.skill_levels[10] = 2;
    fighter.spirit = 1000;
    for (int pass = 0; pass < 2; ++pass) {
        fighter.weather = pass ? Character::kFastRecharge : Character::kNoWeather;
        fighter.position.y = 0;
        // The capture checks the terrain under the opponent, even when
        // Yuyuko stands on a lower section of the stage.
        const float previous_height = g_GroundHeight[820];
        g_GroundHeight[820] = 40;
        target.position.x = 820;
        target.position.y = 40;
        fighter.SetAction(550 + pass);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_values[0] == (pass ? 15 : 10));
        assert(fighter.objects->Active().back()->action == 822);
        assert(fighter.objects->Active().back()->parameters[2] == 2);
        assert(!fighter.collision_limit);
        target.position.y = 41;
        fighter.Update();
        assert(fighter.collision_limit == 1);
        g_GroundHeight[820] = previous_height;
        fighter.position.y = 300;
        fighter.collision = pass ? AttackObject::kArmoredHit : AttackObject::kHitContact;
        fighter.Update();
        assert(fighter.sequence == 3 && target.action == 101);
        assert(g_Camera.lock_y && g_Camera.fixed_position.y == 300);
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 4 && !target.clamp_horizontal);
        BeforeNextFrame(fighter, 1);
        impact.attacker = &fighter;
        impact.target = &target;
        impact.hits = 0;
        fighter.Update();
        assert(impact.hits == 1 && impact.rate == 850 && impact.scale);
        assert(impact.base_damage == (pass ? 1500 : 1200));
        assert(!g_Camera.lock_y && target.clamp_horizontal);
        assert(target.action == 71 && target.limit == 100);
        assert(fighter.state[Yuyuko::kCaptureCount] == 1 + pass);
        assert(fighter.state[Yuyuko::kCaptureTimer] == 100 + 20 * pass);
        assert(fighter.objects->Active().back()->parameters[2] == 3);
        assert(fighter.objects->Active().back()->parameters[3] == pass * 45);
    }
    g_BattleManager = 0;
    std::memset(&impact, 0, sizeof(impact));
}

void TestYuyukoPairs() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(5, 0);
    const int offsets[] = { 125, 150, 170, 180 };
    for (int air = 0; air < 2; ++air) {
        fighter.position.x = 600;
        fighter.position.y = air ? 300 : 0;
        fighter.direction = air ? -1 : 1;
        fighter.SetAction(607 + 50 * air);
        fighter.SetSequence(1);
        const size_t start = fighter.objects->Active().size();
        for (int n = 0; n < 4; ++n) {
            fighter.sequence_time = n * 15;
            YuyukoDraw scatter(2 * n + air, 30);
            fighter.Update();
            scatter.CheckNext();
            assert(fighter.objects->Active().size() == start + 2 * (n + 1));
            assert(fighter.action_data[0] == n + 1);
            std::list<CharacterObject*>::reverse_iterator it = fighter.objects->Active().rbegin();
            const CharacterObject& back = **it++;
            const CharacterObject& front = **it;
            assert(front.action == 857 && back.action == 857);
            assert(front.layer == -1 && back.layer == 1);
            assert(front.position.x == 600 + fighter.direction * offsets[n]);
            assert(back.position.x == 600 - fighter.direction * offsets[n]);
            assert(front.position.y == 100 + n * 60 + air * 300);
            assert(back.position.y == front.position.y);
            const float angle = front.parameters[0];
            const float maximum = static_cast<float>(9 - n * 6);
            const float expected = maximum - scatter.value * 0.1f;
            assert(angle >= expected - 0.00001f && angle <= expected + 0.00001f);
            assert(back.parameters[0] == angle);
            assert(front.parameters[1] == 35 && front.parameters[2] == 12);
        }
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 2 && fighter.objects->Active().size() == start + 8);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        fighter.SetSequence(1);
        fighter.sequence_time = 0;
        fighter.action_data[0] = -1;
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 8);
#endif
    }
    g_BackgroundManager = 0;
}

void TestYuyukoRepeat() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.auxiliary_textures.assign(5, 0);
    fighter.position.x = 600;
    fighter.position.y = 0;
    fighter.direction = -1;
    fighter.SetAction(609);
    assert(fighter.collision_limit == 7);
    fighter.collision = AttackObject::kHitContact;
    const size_t initial = fighter.objects->Active().size();
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.collision == AttackObject::kHitContact && fighter.action_data[1] == 1);
    assert(fighter.objects->Active().size() == initial + 1);
    const CharacterObject& ring = *fighter.objects->Active().back();
    assert(ring.action == 859 && ring.layer == -1 && ring.parameters[2] == 2);
    fighter.Update();
    assert(fighter.collision == AttackObject::kNoContact && fighter.action_data[1] == 0);

    // The fifth pass through frame 5 starts the dash on the following tick.
    for (int pass = 1; pass <= 5; ++pass) {
        BeforeNextFrame(fighter, 5);
        fighter.Update();
        assert(fighter.sequence == (pass == 5 ? 2 : 1));
        assert(fighter.action_data[0] == (pass == 5 ? 4 : pass));
    }
    assert(fighter.action_data[2] == 0);
    const unsigned before = played_sound_count;
    for (int tick = 1; tick <= 31; ++tick) {
        fighter.Update();
        assert(fighter.action_data[2] == tick);
        // Ticks 1, 11 and 21 spawn in front. Tick 31 keeps the cue but omits the spawn.
        const int count = tick <= 10 ? 1 : tick <= 20 ? 2 : 3;
        assert(fighter.objects->Active().size() == initial + 1 + count);
        const CharacterObject& dash = *fighter.objects->Active().back();
        assert(dash.action == 859 && dash.layer == 1 && dash.parameters[2] == 0);
        if (tick == 5) {
            assert(fighter.speed.x == 8);
            effects.Check(fighter, 127, fighter.position.x, fighter.position.y, -1);
        }
    }
    assert(played_sound_count - before == 32);
    g_BackgroundManager = 0;
}

void TestYuyukoOrbit() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.auxiliary_textures.assign(5, 0);
    for (int level = 1; level <= 4; ++level) {
        const size_t start = fighter.objects->Active().size();
        fighter.SetAction(619);
        fighter.state[Yuyuko::kOrbitLevel] = level;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        const int count = 4 + 2 * level;
        assert(fighter.render_mode == kGrayscale && fighter.action_values[3] == 5);
        assert(fighter.objects->Active().size() == start + 2 * count);
        const CharacterObject& last = *fighter.objects->Active().back();
        assert(last.action == 869 && last.parameters[2] == 4);
        assert(last.parameters[3] == 20 + level * 5 && last.direction == -1);
        fighter.SetSequence(2);
        fighter.sequence_time = 60;
        fighter.Update();
        const size_t burst = (count + 2) * (level + 1);
        assert(fighter.objects->Active().size() == start + 2 * count + burst);
        assert(fighter.objects->Active().back()->parameters[2] == 5);
        assert(fighter.objects->Active().back()->direction == 1);
        fighter.sequence_time = 90;
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 2 * count + 2 * burst);
        assert(fighter.objects->Active().back()->direction == -1);
        fighter.sequence_time = 180;
        fighter.Update();
        assert(fighter.sequence == 3 && fighter.render_mode == kNormal);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // Enter directly at the release, bypassing frame 2 and the orbit setup.
    const int invalid[] = { -1, 0, 5 };
    for (int i = 0; i < 3; ++i) {
        const size_t start = fighter.objects->Active().size();
        fighter.SetAction(619);
        fighter.SetSequence(2);
        fighter.sequence_time = 60;
        fighter.state[Yuyuko::kOrbitLevel] = invalid[i];
        fighter.action_values[4] = 6;
        fighter.action_data[4] = 0;
        fighter.Update();
        // The independent 859 spawner still fires at a zero offset.
        if (!invalid[i]) {
            assert(fighter.objects->Active().size() == start + 1);
            assert(fighter.objects->Active().back()->action == 859);
        } else {
            assert(fighter.objects->Active().size() == start);
        }
    }
#endif
    g_BackgroundManager = 0;
}

void TestYuyukoFade() {
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    for (int reverse = 0; reverse < 2; ++reverse) {
        fighter.SetAction(725 + reverse);
        fighter.position.x = 640;
        fighter.channels.alpha = 255;
        fighter.SetSequence(1);
        fighter.Update();
        // 725 also runs the 726 step unless its first advance enters sequence 4.
        assert(fighter.sequence_time == (reverse ? 1 : 2));
        assert(fighter.channels.alpha == (reverse ? 249 : 243));
        fighter.channels.alpha = 3;
        fighter.Update();
        assert(!fighter.channels.alpha);
        BeforeNextSequence(fighter, 3);
        YuyukoDraw jump(30 + reverse, 300);
        fighter.Update();
        jump.CheckNext();
        const float offset = (reverse ? -1 : 1) * (fighter.position.x - 640);
        assert(offset == 250 + jump.value);
        assert(fighter.channels.alpha == (reverse ? 0 : 6));
        fighter.channels.alpha = 253;
        BeforeNextSequence(fighter, 4);
        fighter.Update();
        assert(fighter.sequence == 4 && !fighter.sequence_time);
        assert(fighter.channels.alpha == 255);
    }
}

void TestYuyukoStory() {
    const int previous = g_Difficulty;
    const int turns[4] = { 20, 15, 12, 10 };
    Setup setup(kYuyuko);
    Yuyuko fighter(&setup);
    Prepare(fighter);
    EffectTrace effects;
    fighter.direction = 1;
    fighter.position.x = 600;
    fighter.position.y = 300;
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        const size_t initial = fighter.objects->Active().size();
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.objects->Active().size() == initial + 2);
        assert(fighter.objects->Active().back()->parameters[2] == 5);
        const int rings = level < 2 ? 1 : level;
        const unsigned calls_before_ring = played_sound_count;
        for (int n = 0; n < rings; ++n) {
            fighter.sequence_time = 60 * n;
            YuyukoDraw rotation(level * 3 + n, 360);
            fighter.Update();
            rotation.CheckNext();
            const CharacterObject& last = *fighter.objects->Active().back();
            assert(last.action == 900 && last.parameters[2] == 0);
            assert(last.parameters[0] == 320 + rotation.value);
            assert(last.parameters[1] == 700);
        }
        assert(fighter.objects->Active().size() == initial + 2 + rings * 9);
        // The lower two difficulties replay the cue on each projectile.
        assert(played_sound_count - calls_before_ring == (level < 2 ? 9 : rings));
        fighter.sequence_time = 90 + level * 30;
        fighter.Update();
        assert(fighter.sequence == 2);
        const size_t start = fighter.objects->Active().size();
        fighter.SetAction(720);
        fighter.SetSequence(1);
        fighter.Update();
        const CharacterObject& first = *fighter.objects->Active().back();
        assert(first.action == 901 && first.parameters[2] == 5);
        assert(first.parameters[1] == 6);
        const int interval = 20 - 5 * level;
        fighter.sequence_time = interval - 1;
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 2);
        fighter.sequence_time = interval;
        fighter.Update();
        assert(fighter.objects->Active().size() == start + 4);
        assert(fighter.objects->Active().back()->parameters[0] ==
               first.parameters[0] + turns[level]);
    }
    g_Difficulty = previous;
}

void TestYuyukoUpdate() {
    TestYuyukoFlight();
    TestYuyukoFans();
    TestYuyukoFanWaves();
    TestYuyukoAirFans();
    TestYuyukoBoundaries();
    TestYuyukoArcs();
    TestYuyukoPetals();
    TestYuyukoSkillShots();
    TestYuyukoCapture();
    TestYuyukoPairs();
    TestYuyukoRepeat();
    TestYuyukoOrbit();
    TestYuyukoFade();
    TestYuyukoStory();
}

} // namespace
