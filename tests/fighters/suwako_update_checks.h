#pragma once

namespace {

void PrepareSuwako(Suwako& fighter) {
    Prepare(fighter);
    fighter.objects->ClearObjects();
    fighter.auxiliary_textures.assign(16, 0);
    fighter.hp = fighter.max_hp = 10000;
    fighter.spirit = 1000;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.skill_chain_count = 0;
    fighter.direction = 1;
    fighter.position.x = 640;
    fighter.position.y = 0;
    std::memset(&fighter.input, 0, sizeof(fighter.input));
    std::memset(fighter.skill_levels, 0, sizeof(fighter.skill_levels));
}

void TestSuwakoStatus() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.opponent = &fighter;
    unsigned int previous_frame = g_BattleFrame;
    g_BattleFrame = 9;
    fighter.hit_stop = 1;
    fighter.skill_levels[3] = 1;
    fighter.skill_levels[7] = 3;
    target.defense_scale = 1;
    fighter.curse_type = 1;
    fighter.curse_time = 2;
    fighter.Update();
    assert(fighter.center_x == 0 && fighter.center_y == 106);
    assert(!fighter.frame_time && fighter.curse_time == 1 && fighter.curse_type == 1);
    assert(target.defense_scale == 1.25f);
    assert(fighter.objects->Active().empty());
    g_BattleFrame = 10;
    fighter.Update();
    assert(!fighter.curse_type && !fighter.curse_time);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().front()->action == 825);
    assert(fighter.objects->Active().front()->parameters[2] == 4);
    fighter.curse_type = 2;
    fighter.curse_time = 1;
    fighter.break_wrong_guard = 0;
    fighter.Update();
    assert(fighter.break_wrong_guard && !fighter.curse_time);
    fighter.curse_type = 3;
    fighter.curse_time = 1;
    fighter.Update();
    assert(fighter.damage_reflection == 0.4f);

    // The three indicators are created once. Level two supplies 80 ticks
    // including the attack frame that activates the bonus.
    g_BattleFrame = 11;
    fighter.objects->ClearObjects();
    fighter.skill_levels[11] = 2;
    fighter.bonus_condition = 3;
    fighter.attack_scale = 1;
    target.action = 299;
    fighter.Update();
    assert(fighter.bonus_orbs_active && !fighter.attack_bonus_time);
    assert(fighter.objects->Active().size() == 3);
    assert(fighter.objects->Active().front()->action == 827);
    assert(fighter.objects->Active().front()->parameters[0] == 0);
    assert(fighter.objects->Active().back()->parameters[0] == 240);
    target.action = 300;
    fighter.Update();
    assert(fighter.attack_bonus_time == 79);
    assert(fighter.attack_scale > 1.29f && fighter.attack_scale < 1.31f);
    target.action = Character::kIdle;
    fighter.Update();
    assert(fighter.attack_bonus_time == 78 && fighter.objects->Active().size() == 3);
    fighter.skill_levels[11] = 0;
    fighter.Update();
    assert(fighter.bonus_condition == 0 && fighter.attack_bonus_time == 0);
    g_BattleFrame = previous_frame;
}

void TestSuwakoLandings() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    PrepareSuwako(fighter);
    for (int id = 502; id <= 503; ++id) {
        fighter.SetAction(id);
        fighter.SetSequence(3);
        fighter.position.y = -1;
        fighter.speed.y = -3;
        fighter.airborne = false;
        fighter.Update();
        assert(fighter.sequence == 5 && fighter.frame_time == 1 && fighter.sequence_time == 1);
        assert(fighter.position.y == 0 && fighter.speed.y == 0);
    }

    for (int id = 542; id <= 543; ++id) {
        fighter.SetAction(id);
        fighter.skill_levels[2] = 1;
        fighter.position.y = 160;
        fighter.speed.y = 0;
        fighter.gravity.y = 0;
        fighter.spirit = 1000;
        fighter.SetFrame(1);
        fighter.frame_time = 2;
        fighter.Update();
        assert(fighter.frame == 1 && fighter.frame_time == 3 && fighter.spirit == 1000);
        fighter.Update();
        assert(fighter.frame == 2 && fighter.frame_time == 0 && fighter.spirit == 800);
        assert(fighter.speed.x == (id == 542 ? 7.5f : 12.5f));
        assert(fighter.speed.y == 5 && fighter.gravity.y == 0.75f);
    }
}

void TestSuwakoSpellGravity() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    PrepareSuwako(fighter);
    for (int air = 0; air <= 1; ++air) {
        fighter.SetAction(air ? 653 : 603);
        fighter.SetSequence(air ? 1 : 3);
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.gravity.y = 0;
        fighter.sequence_time = 74;
        fighter.Update();
        assert(fighter.sequence == (air ? 1 : 3) && fighter.sequence_time == 75);
        fighter.Update();
        assert(fighter.sequence == (air ? 2 : 4) && fighter.sequence_time == 0);
        assert(fighter.gravity.y == (air ? 0.5f : 0.0f));

        fighter.SetAction(air ? 659 : 609);
        fighter.SetSequence(4);
        fighter.position.y = air ? 200.0f : 0.0f;
        fighter.gravity.y = 0;
        fighter.sequence_time = 39;
        fighter.Update();
        assert(fighter.sequence == 4 && fighter.sequence_time == 40);
        fighter.Update();
        assert(fighter.sequence == 5 && !fighter.sequence_time);
        assert(fighter.gravity.y == (air ? 0.5f : 0.0f));
    }
}

void TestSuwakoCapture() {
    TestBattle battle;
    CBattleManagerBase* previous = g_BattleManager;
    g_BattleManager = &battle;
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    EffectTrace effects;
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.opponent = &fighter;
    fighter.SetAction(608);
    fighter.SetSequence(1);
    fighter.action_data[0] = 1;
    target.position.y = 100;
    target.speed.x = 8;
    target.speed.y = 4;
    target.shadow = true;
    target.clamp_vertical = true;
    fighter.Update();
    assert(fighter.sequence == 3 && !fighter.sequence_time);
    assert(fighter.action_data[1] == 60 && fighter.action_data[2] == 150);
    assert(!target.shadow && !target.clamp_vertical && target.action == 100);
    assert(target.speed.x == 0 && target.speed.y == 0);
    assert(fighter.objects->Active().size() == 3);
    assert(fighter.objects->Active().front()->action == 1251);
    assert(fighter.objects->Active().back()->action == 858);
    impact.attacker = &fighter;
    impact.target = &target;
    impact.hits = 0;
    fighter.sequence_time = 167;
    fighter.Update();
    assert(!impact.hits);
    fighter.sequence_time = 171;
    fighter.Update();
    assert(impact.hits == 1 && impact.base_damage == 50 && impact.rate == 999 && impact.scale);
    fighter.weather = Character::kShortenOnCardUse;
    fighter.sequence_time = 283;
    fighter.Update();
    assert(impact.hits == 2 && impact.base_damage == 62);
    fighter.sequence_time = 287;
    fighter.Update();
    assert(impact.hits == 2);
    fighter.sequence_time = 299;
    fighter.Update();
    assert(impact.hits == 3 && impact.base_damage == 6250 && impact.rate == 850);
    assert(target.shadow && target.clamp_vertical && target.action == 71);
    assert(target.recovery_delay == 6000 && target.limit == 100);
    assert(target.knockback.x == 5 && target.knockback.y == 17.5f);
    assert(fighter.sequence == 4);
    impact.attacker = 0;
    impact.target = 0;
    g_BattleManager = previous;
}

void TestSuwakoWalkJumps() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.position.x = 470;
    fighter.input.vertical = -1;
    const int jumps[] = {Character::kJumpForward, Character::kJump, Character::kJumpBack};
    for (int walk = Character::kWalkForward; walk <= Character::kWalkBack; ++walk) {
        for (int horizontal = -1; horizontal <= 1; ++horizontal) {
            fighter.direction = 1;
            fighter.SetAction(walk);
            fighter.input.horizontal = horizontal;
            fighter.Update();
            assert(fighter.direction == -1 && fighter.action == jumps[horizontal + 1]);
            assert(!fighter.sequence_time);
        }
    }
}

void TestSuwakoShotCharge() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.position.x = 810;
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    EffectTrace effects;

    fighter.SetAction(400);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(shots.empty() && fighter.action_data[0] == 1);
    assert(fighter.spirit == 800 && fighter.recharge_delay == 45);
    for (int tick = 0; tick <= 12; ++tick) {
        fighter.Update();
        assert(shots.size() == static_cast<unsigned>(tick < 12 ? tick / 3 + 1 : 4));
    }
    assert(shots.back()->action == 800 && shots.back()->parameters[1] == 7);
    assert(fighter.collision == AttackObject::kHitContact && fighter.card_gauge == 30);

    // Releasing before the first charge tick takes off immediately. A held
    // shot waits at least 15 ticks, flashes at 30 and takes off at 45.
    for (int charge = 0; charge <= 2; ++charge) {
        fighter.objects->ClearObjects();
        fighter.SetAction(405);
        fighter.position.y = 160;
        fighter.input.buttons[1] = charge != 0;
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        if (charge) {
            assert(fighter.sequence == 1 && fighter.action_data[0] == 1);
            assert(effects.last_id == 62);
            fighter.input.buttons[1] = charge == 2;
            fighter.sequence_time = 13;
            fighter.Update();
            assert(fighter.sequence == 1);
            if (charge == 2) {
                fighter.sequence_time = 29;
                fighter.Update();
                assert(fighter.sequence == 1 && fighter.action_data[0] == 2);
                fighter.sequence_time = 44;
            }
            fighter.Update();
        }
        assert(fighter.sequence == 2 && !fighter.sequence_time);
        assert(fighter.speed.x == 2 && fighter.speed.y == 8.5f && fighter.gravity.y == 0.4f);
        BeforeNextFrame(fighter, 3);
        fighter.Update();
        assert(shots.size() == 1 && shots.front()->action == 801);
        assert(shots.front()->parameters[1] == 17.5f && shots.front()->parameters[3] == charge);
    }
}

void TestSuwakoOrbitingShots() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    PrepareSuwako(fighter);
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    for (int air = 0; air < 2; ++air) {
        for (int held = 0; held < 2; ++held) {
            fighter.objects->ClearObjects();
            fighter.SetAction(air ? 414 : 412);
            fighter.position.y = air ? 160.0f : 0.0f;
            fighter.input.buttons[2] = held;
            fighter.SetSequence(1);
            fighter.sequence_time = held ? 60 : 0;
            fighter.Update();
            assert(fighter.sequence == 2 && !fighter.sequence_time);
            assert(shots.size() == 1 && shots.front()->action == 806);
            assert(shots.front()->parameters[1] >= 75 && shots.front()->parameters[1] < 200);
            assert(!fighter.release_orbiting_shots);
            BeforeNextFrame(fighter, 1);
            fighter.Update();
            assert(fighter.release_orbiting_shots && fighter.collision == AttackObject::kHitContact);
            assert(fighter.recharge_delay == 60);
        }
    }
    assert(fighter.spirit == 200 && fighter.card_gauge == 200);
}

void TestSuwakoStory() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.opponent = &fighter;
    EffectTrace effects;
    const int saved_difficulty = g_Difficulty;
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        fighter.objects->ClearObjects();
        fighter.SetAction(710);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        assert(fighter.action_data[0] == (level ? 90 : 120));
        assert(fighter.action_data[1] == level + 2 && fighter.action_data[2] == 60);
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(shots.size() == 2 && shots.front()->action == 900 && shots.back()->action == 900);
        assert(shots.front()->position.x + shots.back()->position.x == 2 * target.position.x);
        assert(shots.front()->direction == -shots.back()->direction);
        assert(shots.front()->parameters[2] == (level < 2 ? 8 : 9));
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.sequence == 4 && fighter.action_data[1] == level + 1);
        fighter.SetSequence(3);
        fighter.action_data[1] = 0;
        fighter.sequence_time = 60;
        fighter.Update();
        assert(fighter.action == 711 && !fighter.sequence_time);
        BeforeNextSequence(fighter, 1);
        fighter.Update();
        BeforeNextSequence(fighter, 3);
        fighter.Update();
        assert(shots.size() == 4 && shots.back()->position.x == 1280);
        assert(shots.back()->parameters[2] == (level < 2 ? 10 : 11));
    }
    g_Difficulty = saved_difficulty;

    fighter.SetAction(720);
    fighter.SetSequence(7);
    fighter.speed.y = -1;
    fighter.position.y = -2;
    fighter.Update();
    assert(fighter.sequence == 8 && !fighter.sequence_time && !fighter.speed.y && !fighter.position.y);

    fighter.SetAction(759);
    fighter.position.y = 180;
    fighter.story_countdown = 300;
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.action_data[1] == 90);
    fighter.Update();
    assert(fighter.action_values[0] >= 640 && fighter.action_values[0] < 960);
    assert(fighter.action_values[1] >= 200 && fighter.action_values[1] < 400);
    fighter.sequence_time = 90;
    fighter.Update();
    assert(fighter.action == 751);

    fighter.SetAction(780);
    fighter.SetSequence(1);
    fighter.speed.y = -2;
    fighter.position.y = 0;
    fighter.Update();
    assert(fighter.direction == -1 && fighter.sequence == 2 && !fighter.speed.y);
    assert(target.action == 788 && target.sequence == 25 && effects.last_id == 3);
}

void TestSuwakoFinalVolley() {
    Setup setup(kSuwako);
    Suwako fighter(&setup);
    Suwako target(&setup);
    PrepareSuwako(fighter);
    PrepareSuwako(target);
    fighter.opponent = &target;
    target.opponent = &fighter;
    const int saved_difficulty = g_Difficulty;
    const short delay[] = {210, 180, 150, 120};
    const short interval[] = {15, 10, 5, 3};
    const float spread[] = {135, 180, 360, 520};
    const std::list<CharacterObject*>& shots = fighter.objects->Active();
    for (int level = 0; level < 4; ++level) {
        g_Difficulty = level;
        for (int phase = 0; phase < 3; ++phase) {
            fighter.SetAction(751);
            fighter.story_countdown = 30;
            fighter.hp = static_cast<short>(phase == 0 ? 10000 : phase == 1 ? 5000 : 2500);
            BeforeNextSequence(fighter, 1);
            fighter.Update();
            assert(fighter.action_data[1] == delay[level] * (4 - phase) / 4);
            assert(fighter.action_data[2] == interval[level]);
            assert(fighter.action_values[0] == spread[level]);
        }
    }

    // The last tick of the hardest pattern fires two pairs and a fifth shot.
    // Advancing immediately at >= 180 drops the whole volley.
    fighter.SetSequence(3);
    fighter.aim_angle = 15;
    fighter.sequence_time = 180;
    fighter.objects->ClearObjects();
    SeedRandom(123);
    unsigned int jitter = RandomRange(10);
    for (int i = 1; i < 10; ++i) {
        RandomU32();
    }
    unsigned int next = RandomU32();
    SeedRandom(123);
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.sequence_time && shots.size() == 5);
    // The narrowed spread is stored before adding the aim angle and jitter.
    assert(fighter.action_values[0] == 509.6f && fighter.aim_angle == 15);
    float first = fighter.action_values[0] + 15 + jitter - 5;
    assert(shots.front()->parameters[0] == first);
    assert(next == RandomU32());
    const int variants[] = {0, 0, 4, 4, 5};
    int index = 0;
    for (std::list<CharacterObject*>::const_iterator it = shots.begin(); it != shots.end(); ++it) {
        assert((*it)->action == 940 && (*it)->parameters[2] == variants[index++]);
        assert((*it)->parameters[3] == 1080);
    }
    fighter.objects->ClearObjects();
    fighter.SetSequence(3);
    fighter.sequence_time = 181;
    float previous = fighter.action_values[0];
    fighter.Update();
    assert(fighter.sequence == 4 && !fighter.sequence_time && shots.empty());
    assert(fighter.action_values[0] == previous);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (short n = 0; n < 2; ++n) {
        fighter.SetSequence(3);
        fighter.sequence_time = 60;
        fighter.action_data[2] = n;
        fighter.Update();
        assert(fighter.sequence_time == 61 && shots.empty());
    }
#endif
    g_Difficulty = saved_difficulty;
}

void TestSuwakoUpdate() {
    TestSuwakoStatus();
    TestSuwakoLandings();
    BackgroundManager background;
    BackgroundManager* previous = g_BackgroundManager;
    g_BackgroundManager = &background;
    TestSuwakoWalkJumps();
    TestSuwakoShotCharge();
    TestSuwakoOrbitingShots();
    TestSuwakoStory();
    TestSuwakoFinalVolley();
    TestSuwakoSpellGravity();
    TestSuwakoCapture();
    g_BackgroundManager = previous;
}

} // namespace
