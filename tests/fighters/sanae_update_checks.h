#pragma once

namespace {

// A normal reset creates six gauge sprites. Clear those before checking
// which objects a single update adds to the player's pool.
void PrepareSanae(Sanae& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(1, 0);
    assert(fighter.objects->Active().size() == 6);
    fighter.objects->ClearObjects();
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
}

void TestSanaeWind() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;

    // Hit stop pauses movement but still consumes wind and assist time.
    fighter.wind_speed = 1.2f;
    fighter.wind_direction = 1;
    fighter.assist_cooldowns[0] = 2;
    fighter.assist_cooldowns[1] = 1;
    fighter.hit_stop = 1;
    fighter.Update();
    assert(!fighter.center_x && fighter.center_y == 86);
    assert(fighter.position.x == 640 && !fighter.frame_time);
    assert(fighter.wind_speed == 1.0f && fighter.assist_cooldowns[0] == 1);
    assert(!fighter.assist_cooldowns[1]);

    // With the opponent set to the same actor, a single time stop freezes
    // both sides. The stored wind applies on the first tick after release.
    fighter.hit_stop = 0;
    fighter.time_stop = 1;
    fighter.Update();
    assert(fighter.position.x == 640 && !fighter.frame_time);
    assert(fighter.wind_speed == 1.0f && fighter.assist_cooldowns[0] == 1);
    fighter.time_stop = 0;
    fighter.Update();
    assert(fighter.position.x == 641 && fighter.frame_time == 1);
    assert(!fighter.assist_cooldowns[0] && !fighter.assist_cooldowns[1]);

    fighter.position.x = 40;
    fighter.wind_direction = -1;
    fighter.Update();
    assert(fighter.position.x == 41);
    fighter.position.x = 1240;
    fighter.wind_direction = 1;
    fighter.Update();
    assert(fighter.position.x == 1239);

    fighter.SetAction(Character::kFalling);
    fighter.position.y = 679;
    fighter.wind_speed = 3;
    fighter.wind_angle = 90;
    fighter.Update();
    assert(fighter.position.y == 680);
    fighter.position.y = 690;
    fighter.Update();
    assert(fighter.position.y == 690);
    fighter.position.y = 1;
    fighter.wind_angle = -90;
    fighter.Update();
    assert(fighter.position.y == 0 && fighter.action == Character::kLand);
}

// The last sequence in the shared fixture wraps back to sequence zero.
void FinishSanaeAction(Sanae& fighter) {
    BeforeNextSequence(fighter, 16);
    fighter.Update();
}

void TestSanaeWakeup() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;

    // The final wakeup starts crouched, unlike the two moving recoveries.
    fighter.SetAction(Character::kLastWakeup);
    FinishSanaeAction(fighter);
    assert(fighter.action == Character::kCrouching);
    fighter.SetAction(Character::kLastWakeup);
    fighter.input.vertical = 1;
    FinishSanaeAction(fighter);
    assert(fighter.action == Character::kStartCrouch);

    fighter.input.vertical = 0;
    fighter.SetAction(Character::kFirstWakeup);
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.speed.x == 14.5f && fighter.speed.y == 6 && fighter.gravity.y == 0.5f);
    fighter.SetAction(198);
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.speed.x == -14.5f && fighter.speed.y == 6 && fighter.gravity.y == 0.5f);
}

void CheckSanaeFan(short action, int level, int count) {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(action);
    fighter.skill_levels[5] = static_cast<char>(level);
    fighter.spirit = 1000;
    if (action >= 527) {
        fighter.position.y = 50;
    }
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.collision == AttackObject::kHitContact);
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count));
    const int angles[] = {45, 20, -45, -20, -90, 90};
    int i = 0;
    for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, ++i) {
        const CharacterObject& shot = **it;
        assert(shot.action == 816 && shot.direction == 1);
        assert(shot.position.x == 643 && shot.position.y == fighter.position.y + 110);
        assert(shot.parameters[0] == angles[i]);
        assert(shot.parameters[1] == 15 && !shot.parameters[2]);
    }
    fighter.Update();
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count));
}

// These actions all end a sequence early, but sample the timers on
// different sides of Advance. The new sequence must still be on tick zero.
void TestSanaeSequenceEnds() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;

    fighter.SetAction(512);
    fighter.SetSequence(1);
    fighter.position.y = 100;
    fighter.sequence_time = 8;
    fighter.input.buttons[1] = 0;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.sequence_time == 9 && !fighter.charging);
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time && !fighter.frame_time);

    for (short action = 527; action <= 528; ++action) {
        fighter.SetAction(action);
        fighter.position.y = -1;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.sequence == 1 && !fighter.sequence_time);
        assert(!fighter.speed.y && !fighter.position.y);
    }

    for (short action = 565; action <= 566; ++action) {
        fighter.SetAction(action);
        fighter.skill_levels[7] = 4;
        BeforeNextSequence(fighter, 2);
        fighter.Update();
        assert(fighter.sequence == 3 && !fighter.sequence_time);

        fighter.skill_levels[7] = 3;
        BeforeNextSequence(fighter, 2);
        fighter.Update();
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        BeforeNextFrame(fighter, 2);
        fighter.Update();
        assert(fighter.sequence == 3 && !fighter.sequence_time);
    }

    fighter.SetAction(606);
    fighter.SetSequence(2);
    fighter.sequence_time = 28;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.sequence_time == 29);
    fighter.Update();
    assert(fighter.sequence == 3 && !fighter.sequence_time);

    const short rays[] = {608, 658};
    for (int i = 0; i < 2; ++i) {
        fighter.SetAction(rays[i]);
        for (short sequence = 1; sequence <= 3; sequence += 2) {
            fighter.SetSequence(sequence);
            fighter.sequence_time = 40;
            fighter.Update();
            assert(fighter.sequence == sequence && fighter.sequence_time == 41);
            fighter.Update();
            assert(fighter.sequence == sequence + 1 && !fighter.sequence_time);
        }
    }
    assert(fighter.objects->Active().empty());
}

void TestSanaeOrbit() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(600);
    fighter.SetSequence(3);
    fighter.sequence_time = 3;
    fighter.action_values[0] = 90;
    fighter.Update();
    assert(fighter.objects->Active().empty());
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& second = *fighter.objects->Active().back();
    assert(first.action == 850 && second.action == 850);
    assert(first.position.x == second.position.x);
    assert(first.position.y == -50 && second.position.y == 50);
    assert(first.parameters[3] == 90 && second.parameters[3] == 90);
    assert(fighter.action_values[0] == 125 && fighter.action_values[1] == 57);
    fighter.sequence_time = 59;
    fighter.Update();
    assert(fighter.sequence == 3 && fighter.objects->Active().size() == 4);
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.sequence_time);
}

void TestSanaeDive() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(605);
    fighter.SetSequence(1);
    fighter.sequence_time = 29;
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.position.y == 1000);
    assert(fighter.speed.y == -65 && fighter.gravity.y == 0.5f);
    fighter.position.y = -1;
    fighter.Update();
    assert(fighter.sequence == 3 && !fighter.sequence_time && !fighter.frame_time);
    assert(!fighter.speed.y && !fighter.position.y);
    assert(fighter.objects->Active().size() == 2);
    const CharacterObject& first = *fighter.objects->Active().front();
    const CharacterObject& second = *fighter.objects->Active().back();
    assert(first.action == 855 && first.parameters[2] == 2);
    assert(second.action == 855 && second.parameters[2] == 4);
    fighter.Update();
    assert(fighter.sequence_time == 1 && fighter.objects->Active().size() == 2);
}

void CheckSanaeSpread(int level, bool air) {
    Setup setup(kSanae);
    Sanae target(&setup);
    Sanae fighter(&setup);
    PrepareSanae(target);
    PrepareSanae(fighter);
    target.position.x = 900;
    fighter.opponent = &target;
    EffectTrace effects;
    const int difficulty = g_Difficulty;
    g_Difficulty = level;
    fighter.SetAction(air ? 711 : 710);
    BeforeNextSequence(fighter, 1);
    fighter.sequence_time = 1;
    SeedRandom(1);
    fighter.Update();
    const int delay[] = {90, 60, 45, 30};
    const int count[] = {5, 7, 12, 24};
    const int step[] = {30, 20, 15, 15};
    assert(fighter.action_data[0] == delay[level] + (air ? 30 : 0));
    assert(fighter.action_values[1] == count[level] && fighter.action_values[2] == step[level]);
    assert(fighter.objects->Active().empty());
    const unsigned after = RandomU32();
    SeedRandom(1);
    if (air) {
        assert(fighter.speed.x == RandomRange(18));
        assert(RandomRange(50) == 49 && fighter.speed.y == 17.4f);
    }
    assert(after == RandomU32());

    BeforeNextSequence(fighter, air ? 6 : 3);
    fighter.Update();
    assert(fighter.objects->Active().size() == static_cast<unsigned>(count[level]));
    const int recovery[2][4] = {{120, 60, 50, 40}, {60, 50, 40, 30}};
    assert(fighter.action_data[0] == recovery[air][level]);
    int i = 0;
    for (std::list<CharacterObject*>::iterator it = fighter.objects->Active().begin();
         it != fighter.objects->Active().end(); ++it, ++i) {
        const CharacterObject& shot = **it;
        assert(shot.action == 900 && shot.parameters[1] == 15 && !shot.parameters[2]);
        assert(shot.parameters[0] == step[level] * (i - count[level] * 0.5f));
    }
    fighter.sequence_time = fighter.action_data[0];
    fighter.Update();
    assert(fighter.sequence == (air ? 6 : 3));
    fighter.Update();
    assert(fighter.sequence == (air ? 7 : 4) && !fighter.sequence_time);
    g_Difficulty = difficulty;
}

void TestSanaeArmor() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.hit_stop = 1;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.hand.resize(1);
    fighter.cards = 1;
    fighter.hand[0].id = 3;
    fighter.story_armor_state = 1;
    fighter.accumulated_damage = 0;
    fighter.attack_frame->unknown_a0[2] = 0;
    fighter.Update();
    assert(fighter.damage_accumulation_scale == 2 && fighter.defense_scale == 0.25f);
    fighter.attack_frame->unknown_a0[2] = 1;
    fighter.Update();
    assert(fighter.story_armor_icon == 3 && fighter.damage_accumulation_scale == 3.5f);
    fighter.hand[0].id = 4;
    fighter.attack_frame->unknown_a0[2] = 2;
    fighter.Update();
    assert(fighter.damage_accumulation_scale == 7.5f);
    fighter.attack_frame->unknown_a0[2] = 0;
    fighter.accumulated_damage = fighter.max_hp;
    fighter.Update();
    assert(fighter.story_armor_state == 2 && fighter.break_time == 299);
    assert(fighter.break_duration == 300 && fighter.recovery_delay == 6000);
    fighter.break_time = 1;
    fighter.Update();
    assert(fighter.story_armor_state == 1 && !fighter.accumulated_damage);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 1201);
}

void TestSanaeLandings() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    const short actions[] = {
        Character::kFalling, Character::kJumpCancel, Character::kEscapeDown, 306, 307, 308, 309, 417
    };
    for (unsigned i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i) {
        fighter.SetAction(actions[i]);
        fighter.position.y = -1;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.action == Character::kLand && !fighter.position.y);
        assert(!fighter.speed.x && !fighter.speed.y && !fighter.frame_time);
    }
    // The air shots and the story entrance use their own landing animation.
    const short special[] = {414, 415, 795};
    const short landing[] = {2, 3, 1};
    for (int i = 0; i < 3; ++i) {
        fighter.SetAction(special[i]);
        fighter.air_moves = 2;
        fighter.position.y = -1;
        fighter.speed.y = -1;
        fighter.Update();
        assert(fighter.action == special[i] && fighter.sequence == landing[i]);
        assert(!fighter.position.y && !fighter.speed.y && !fighter.frame_time);
        assert(fighter.air_moves == (i == 2 ? 2 : 0));
    }
}

void CheckSanaeStraightShot(bool air) {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(air ? 414 : 410);
    fighter.position.y = air ? 50.0f : 0.0f;
    fighter.input.buttons[2] = 1;
    fighter.spirit = 1000;
    BeforeNextFrame(fighter, 4);
    fighter.Update();
    effects.Check(fighter, 62, air ? 608.0f : 600.0f, air ? 273.0f : 212.0f, 1);
    assert(fighter.sequence == 1 && !fighter.sequence_time);
    assert(fighter.spirit == 1000 && fighter.objects->Active().empty());
    BeforeNextFrame(fighter, 5);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1 && fighter.spirit == 800);
    const CharacterObject& shot = *fighter.objects->Active().front();
    assert(shot.action == 805 && shot.parameters[1] == 20 && shot.parameters[2] == 5);
    if (air) {
        BeforeNextFrame(fighter, 13);
        fighter.Update();
        assert(fighter.gravity.y == 0.5f);
    }
}

void CheckSanaeAssist(bool air) {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(air ? 416 : 412);
    fighter.position.y = air ? 50.0f : 0.0f;
    fighter.SetSequence(1);
    fighter.sequence_time = 10;
    fighter.spirit = 1000;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time);
    assert(fighter.spirit == 1000 && !fighter.assist_active[1]);
    BeforeNextFrame(fighter, 1);
    fighter.Update();
    assert(fighter.spirit == 800 && fighter.assist_active[1]);
    assert(fighter.collision == AttackObject::kHitContact);
}

void TestSanaeEscape() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(Character::kEscapeForward);
    effects.Check(fighter, 69, fighter.position.x, fighter.position.y + 100, 1);
    effects.calls = 0;
    fighter.action_data[0] = 0;
    fighter.input.horizontal = 1;
    BeforeNextSequence(fighter, 1);
    SeedRandom(5489);
    fighter.Update();
    assert(fighter.speed.x == 7.5f && fighter.action_data[0] == 1);
    assert(effects.calls == 3 && effects.last_id == 124);

    // Releasing forward allows the stop on tick 16. Holding it postpones
    // the transition through tick 45, even if the animation hasn't ended.
    fighter.input.horizontal = 0;
    fighter.action_data[0] = 14;
    fighter.Update();
    assert(fighter.action == Character::kEscapeForward);
    fighter.Update();
    assert(fighter.action == Character::kDashStop);
    fighter.SetAction(Character::kEscapeForward);
    effects.Check(fighter, 69, fighter.position.x, fighter.position.y + 100, 1);
    effects.calls = 0;
    fighter.SetSequence(1);
    fighter.input.horizontal = 1;
    fighter.action_data[0] = 44;
    fighter.Update();
    assert(fighter.action == Character::kEscapeForward);
    fighter.Update();
    assert(fighter.action == Character::kDashStop);
}

void TestSanaeStoryCharge() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    PrepareSanae(fighter);
    EffectTrace effects;
    fighter.SetAction(710);
    fighter.SetSequence(1);
    fighter.action_data[0] = 60;
    fighter.sequence_time = 30;
    SeedRandom(5489);
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& particle = *fighter.objects->Active().front();
    const unsigned after = RandomU32();
    SeedRandom(5489);
    assert(particle.action == 970 && particle.parameters[0] == RandomRange(360));
    assert(particle.parameters[1] == RandomRange(400) + 200);
    assert(particle.parameters[2] == static_cast<float>(RandomRange(100) >= 50));
    assert(after == RandomU32());

    fighter.sequence_time = 32;
    fighter.Update();
    assert(fighter.objects->Active().size() == 1);
    fighter.sequence_time = 60;
    fighter.Update();
    assert(fighter.sequence == 2 && !fighter.sequence_time && !fighter.frame_time);
}

void TestSanaeUpdate() {
    BackgroundManager background;
    g_BackgroundManager = &background;
    TestSanaeWind();
    TestSanaeWakeup();
    TestSanaeLandings();
    TestSanaeEscape();
    CheckSanaeStraightShot(false);
    CheckSanaeStraightShot(true);
    CheckSanaeAssist(false);
    CheckSanaeAssist(true);
    CheckSanaeFan(525, 2, 4);
    CheckSanaeFan(526, 3, 6);
    CheckSanaeFan(527, 2, 4);
    CheckSanaeFan(528, 3, 6);
    TestSanaeSequenceEnds();
    TestSanaeOrbit();
    TestSanaeDive();
    for (int level = 0; level < 4; ++level) {
        CheckSanaeSpread(level, false);
        CheckSanaeSpread(level, true);
    }
    TestSanaeStoryCharge();
    TestSanaeArmor();
    g_BackgroundManager = 0;
}

} // namespace
