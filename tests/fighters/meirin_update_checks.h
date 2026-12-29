#pragma once

namespace {

void PrepareMeirin(Meirin& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(15, 0);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.hp = 8000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.counter_damage_scale = 1;
    fighter.recharge_delay = 0;
}

void CheckMeirinCounter(int skill, int level) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    PrepareMeirin(fighter);
    EffectTrace effects;
    fighter.SetAction(skill);
    fighter.skill_levels[9] = static_cast<char>(level);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    const int duration = (4 + level) * (skill == 530 ? 60 : 90);
    assert(fighter.counter_time == duration && fighter.forced_counters == 1);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);
    assert(fighter.recharge_delay == 120 && fighter.collision == AttackObject::kHitContact);
    assert(fighter.objects->Active().size() == 3);
    effects.Check(fighter, 127, 640, 0, -1);
    const CharacterObject& last = *fighter.objects->Active().back();
    assert(last.action == 817 && last.parameters[2] == 1);

    // Counter and color timers run even when animation is frozen by hit stop.
    fighter.hit_stop = 1;
    fighter.Update();
    assert(fighter.counter_time == duration - 1 && !fighter.sequence_time);
    assert(fighter.render_mode == kColor && fighter.counter_tint_angle == 8);
    assert(fighter.mode_color.green == fighter.mode_color.red && !fighter.mode_color.red);
    const float bonus = fighter.counter_damage_scale - (level >= 2 ? 1 + (level - 1) * 0.1f : 1);
    assert(bonus > -0.00001f && bonus < 0.00001f);

    fighter.collision = AttackObject::kBlocked;
    fighter.Update();
    assert(fighter.counter_time == 0 && fighter.forced_counters == 0);
    assert(fighter.render_mode == kColor);
    fighter.Update();
    assert(fighter.render_mode == kNormal);
}

void TestMeirinStrongCounter() {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    PrepareMeirin(fighter);
    EffectTrace effects;
    fighter.SetAction(611);
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    assert(fighter.counter_time == 480 && fighter.forced_counters == 256);
    assert(fighter.objects->Active().size() == 2);
    fighter.collision = AttackObject::kBlocked;
    fighter.Update();
    assert(fighter.counter_time == 480 && fighter.forced_counters == 256);
    assert(!fighter.card_gain_scale && fighter.counter_damage_scale == 2);
    fighter.SetAction(530);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.counter_time == 479 && fighter.forced_counters == 256);
    fighter.counter_time = 1;
    fighter.Update();
    assert(fighter.forced_counters == 0 && !fighter.counter_time);
    fighter.counter_time = 15;
    fighter.forced_counters = 1;
    fighter.hp = 0;
    fighter.Update();
    assert(fighter.forced_counters == 0 && !fighter.counter_time);
}

void CheckMeirinRepeatShot(bool heavy, int level) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    PrepareMeirin(fighter);
    fighter.SetAction(heavy ? 561 : 560);
    fighter.skill_levels[3] = static_cast<char>(level);
    BeforeNextFrame(fighter, heavy ? 15 : 8);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.action_data[0] == 1);
    assert(fighter.objects->Active().empty());

    // The first shot comes one tick after paying the cost. Later shots are
    // seven ticks apart, up to the inclusive final counter value.
    for (int tick = 1; tick <= (heavy ? 30 : 16); ++tick) {
        fighter.Update();
        assert(fighter.objects->Active().size() == static_cast<unsigned>((tick + 6) / 7));
        const CharacterObject& shot = *fighter.objects->Active().back();
        const int pattern = heavy ? (level >= 2 ? 2 : 1) : (level >= 4 ? 2 : level >= 2);
        assert(shot.action == 825 && shot.parameters[2] == pattern);
    }
    if (!heavy) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        if (level == 0) {
            return;
        }
#endif
        fighter.SetFrame(15);
        fighter.duration = 40;
        fighter.frame_time = (level >= 3 ? 5 : 10) - 2;
        fighter.Update();
        assert(fighter.frame == 15);
        fighter.Update();
        assert(fighter.frame == 0);
    }
}

void CheckMeirinImpact(int weather) {
    TestBattle battle;
    g_BattleManager = &battle;
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    Meirin target(&setup);
    PrepareMeirin(fighter);
    PrepareMeirin(target);
    EffectTrace effects;
    fighter.opponent = &target;
    target.opponent = &fighter;
    target.position.x = 800;
    fighter.SetAction(609);
    fighter.SetSequence(1);
    fighter.weather = weather;
    fighter.Update();
    assert(fighter.sequence == 2);
    fighter.collision = AttackObject::kHitContact;
    fighter.Update();
    assert(target.action == 102 && target.recovery_delay == 6000 && fighter.sequence == 3);
    assert(fighter.objects->Active().size() == 21);

    impact.attacker = &fighter;
    impact.target = &target;
    impact.hits = 0;
    fighter.sequence_time = 178;
    fighter.Update();
    assert(!impact.hits);
    fighter.Update();
    assert(impact.hits == 1 && impact.scale && impact.rate == 750);
    assert(impact.base_damage == (weather == Character::kShortenOnCardUse ? 5625 : 4500));
    assert(target.action == 77 && target.limit == 100 && target.knockback.y == 25);
    assert(fighter.sequence == 4 && fighter.objects->Active().size() == 48);
    g_BattleManager = 0;
}

void CheckMeirinOrb(bool heavy, int level, bool hold) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    Meirin target(&setup);
    PrepareMeirin(fighter);
    PrepareMeirin(target);
    fighter.opponent = &target;
    fighter.direction = -1;
    target.position.x = 300;
    fighter.SetAction(heavy ? 566 : 565);
    fighter.skill_levels[7] = static_cast<char>(level);
    fighter.SetSequence(1);
    CharacterFrameData& frame = *fighter.attack_frame;
    const int anchor_x = frame.effect_x;
    const int anchor_y = frame.effect_y;
    const int other_x = frame.secondary_effect_x;
    const int other_y = frame.secondary_effect_y;
    frame.effect_x = 44;
    frame.effect_y = -73;
    frame.secondary_effect_x = 67;
    frame.secondary_effect_y = 18;
    fighter.input.buttons[heavy ? 2 : 1] = 1;
    fighter.charging = 1;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    frame.effect_x = anchor_x;
    frame.effect_y = anchor_y;
    frame.secondary_effect_x = other_x;
    frame.secondary_effect_y = other_y;
    assert(fighter.sequence == 1 && fighter.objects->Active().size() == 3);
    std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
    assert((*it)->action == 826 && (*it)->parameters[2] == 0);
    assert((*it)->position.x == 596 && (*it)->position.y == 73);
    ++it;
    assert((*it)->action == 826 && (*it)->parameters[2] == 1);
    assert((*it)->position.x == 573 && (*it)->position.y == -18);
    ++it;
    assert((*it)->action == 826 && (*it)->parameters[2] == 6);
    assert((*it)->position.x == 530 && (*it)->position.y == 100);

    if (!hold) {
        fighter.input.buttons[heavy ? 2 : 1] = 0;
    }
    const int delay = heavy ? (hold ? 180 : 60) : (hold ? 90 : 20);
    fighter.sequence_time = delay - 1;
    fighter.Update();
    assert(fighter.sequence == 1);
    fighter.Update();
    assert(fighter.sequence == 2);
    // A charging object writes the number of successful contacts to the
    // fighter. The released orb carries it as its fourth parameter.
    fighter.action_data[0] = 5;
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 4);
    const CharacterObject& release = *fighter.objects->Active().back();
    assert(release.action == 826 && release.parameters[2] == 3);
    assert(release.parameters[1] == (level >= 3 ? 25 : 17.5f));
    assert(release.parameters[3] == 5);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50 && fighter.recharge_delay == 120);
}

void CheckMeirinFan(int action) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    Meirin target(&setup);
    PrepareMeirin(fighter);
    PrepareMeirin(target);
    fighter.opponent = &target;
    target.position.x = 900;
    target.position.y = fighter.position.y = action == 401 ? 0.0f : 120.0f;
    fighter.SetAction(action);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.card_gauge == 30 && fighter.recharge_delay == 45);
    assert(fighter.objects->Active().size() == 7);
    const int speed[] = {17, 19, 21, 23, 21, 19, 17};
    int i = 0;
    for (std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, ++i) {
        const CharacterObject& shot = **it;
        assert(shot.action == 801 && shot.parameters[2] == i);
        assert(shot.parameters[1] == speed[i]);
        assert(shot.parameters[0] == (action == 406 ? 60 : 30) - i * 10);
    }
    if (action != 401) {
        BeforeNextFrame(fighter, 9);
        fighter.Update();
        assert(fighter.gravity.y == 0.5f);
        fighter.position.y = -5;
        fighter.Update();
        assert(fighter.sequence == 1 && !fighter.speed.y && !fighter.position.y);
    }
}

void CheckMeirinRisingFan(int difficulty, int count, int spread, int minimum, int range) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    PrepareMeirin(fighter);
    EffectTrace effects;
    g_Difficulty = difficulty;
    fighter.SetAction(710);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_data[1] == count && fighter.action_data[2] == range);
    assert(fighter.action_data[0] == 150 - difficulty * 30);
    assert(fighter.action_values[2] == minimum);
    fighter.sequence_time = fighter.action_data[0];
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time);
    fighter.objects->ClearObjects();
    SeedRandom(1234);
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    const unsigned after = RandomU32();
    // A single fan, two layers which copy its final angle and speed, then
    // thirty evenly spaced rays. Each fan member consumes two random draws.
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count + 32));
    std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
    SeedRandom(1234);
    float angle = 0, speed = 0;
    for (int i = 0; i < count; ++i, ++it) {
        angle = static_cast<float>(RandomRange(spread * 2)) - 25 - fighter.action_values[1];
        speed = RandomRange(range) * 0.1f + minimum;
        const CharacterObject& shot = **it;
        assert(shot.action == 900 && shot.parameters[2] == i % 7 + 5);
        assert(shot.parameters[0] == angle && shot.parameters[1] == speed);
    }
    assert(RandomU32() == after);
    for (int i = 3; i <= 4; ++i, ++it) {
        assert((*it)->parameters[0] == angle && (*it)->parameters[1] == speed);
        assert((*it)->action == 900 && (*it)->parameters[2] == i);
    }
    for (int i = 0; i < 30; ++i, ++it) {
        assert((*it)->action == 855 && (*it)->parameters[0] == i * 12);
        assert((*it)->parameters[1] == 40 && (*it)->parameters[2] == 4);
    }
    fighter.position.y = 200;
    fighter.action_values[0] = 5.75f;
    fighter.action_data[3] = 58;
    fighter.Update();
    assert(fighter.sequence == 3 && fighter.action_values[0] == 5);
    assert(!fighter.collision_limit && fighter.action_data[3] == 59);
    fighter.Update();
    assert(fighter.sequence == 4 && fighter.gravity.y == 0.5f);
}

void CheckMeirinShower(bool air, int difficulty, int duration, int rings) {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    PrepareMeirin(fighter);
    EffectTrace effects;
    g_Difficulty = difficulty;
    fighter.SetAction(air ? 720 : 721);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_data[3] == duration);
    const int rest = air ? 0 : (difficulty >= 2 ? 60 : 90);
    assert(fighter.action_data[4] == rest);
    BeforeNextSequence(fighter, 3);
    fighter.Update();
    fighter.objects->ClearObjects();
    fighter.position.y = air ? 90.0f : 0.0f;
    fighter.sequence_time = duration;
    const int count = difficulty == 3 ? 3 : 2;
    fighter.Update();
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count + rings * 30));
    std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
    for (int i = 0; i < count; ++i, ++it) {
        assert((*it)->action == 910);
        const float offset = (*it)->parameters[0] - (air ? 90 : -90);
        assert(offset >= -fighter.action_values[0] && offset < fighter.action_values[0]);
    }
    for (int r = rings; r > 0; --r) {
        for (int i = 0; i < 30; ++i, ++it) {
            assert((*it)->action == 910 && (*it)->parameters[2] == i % 7);
            const float offset = (*it)->parameters[0] - i * 12;
            assert(offset >= 0 && offset < 6);
            const float speed = (*it)->parameters[1];
            assert(r == 2 ? speed >= 2 && speed < 4 : speed >= 9 && speed < 13.5f);
        }
    }
    if (!air) {
        assert(fighter.sequence == 3);
        fighter.sequence_time = duration + rest;
        fighter.Update();
    }
    assert(fighter.sequence == 4 && fighter.gravity.y == 0.15f);
}

void TestMeirinUpdate() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    CheckMeirinCounter(530, 1);
    CheckMeirinCounter(531, 4);
    TestMeirinStrongCounter();
    CheckMeirinRepeatShot(false, 0);
    CheckMeirinRepeatShot(false, 4);
    CheckMeirinRepeatShot(true, 1);
    CheckMeirinRepeatShot(true, 3);
    CheckMeirinImpact(Character::kNoWeather);
    CheckMeirinImpact(Character::kShortenOnCardUse);
    CheckMeirinOrb(false, 1, false);
    CheckMeirinOrb(false, 3, true);
    CheckMeirinOrb(true, 2, true);
    CheckMeirinOrb(true, 4, false);
    CheckMeirinFan(401);
    CheckMeirinFan(405);
    CheckMeirinFan(406);
    const int difficulty = g_Difficulty;
    CheckMeirinRisingFan(0, 10, 25, 10, 30);
    CheckMeirinRisingFan(1, 15, 30, 8, 70);
    CheckMeirinRisingFan(2, 20, 37, 6, 115);
    CheckMeirinRisingFan(3, 30, 50, 4, 160);
    for (int air = 0; air < 2; ++air) {
        CheckMeirinShower(air != 0, 0, 180, 0);
        CheckMeirinShower(air != 0, 1, 210, 0);
        CheckMeirinShower(air != 0, 2, 210, 1);
        CheckMeirinShower(air != 0, 3, 240, 2);
    }
    g_Difficulty = difficulty;
    g_BackgroundManager = 0;
}

} // namespace
