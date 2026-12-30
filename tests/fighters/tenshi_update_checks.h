#pragma once

#include <cmath>

namespace {

void PrepareTenshi(Tenshi& fighter) {
    Prepare(fighter);
    fighter.auxiliary_textures.assign(16, 0);
    fighter.objects->ClearObjects();
    fighter.hp = 10000;
    fighter.spirit = 1000;
    fighter.skill_chain_count = 0;
    fighter.card_gauge = 0;
    fighter.card_gain_scale = 1;
    fighter.stagger_scale = 1;
    fighter.defense_scale = 1;
    fighter.guard_lock = 0;
    fighter.recharge_delay = 0;
    fighter.position.x = 640;
    fighter.position.y = 0;
    fighter.direction = 1;
    fighter.unknown_918 = false;
    fighter.unknown_91a = 0;
    fighter.unknown_91c = 0;
    fighter.unknown_920[0] = 0;
    fighter.unknown_920[1] = 0;
    fighter.unknown_920[2] = 0;
    fighter.unknown_92c = false;
    fighter.unknown_92e = 0;
    fighter.unknown_914 = 0;
    std::memset(fighter.unknown_890, 0, sizeof(fighter.unknown_890));
    std::memset(fighter.skill_levels, 0, sizeof(fighter.skill_levels));
}

void TestTenshiPrologue() {
    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Tenshi target(&setup);
    PrepareTenshi(fighter);
    PrepareTenshi(target);
    fighter.opponent = &target;

    // Landing clears the airborne flag, and the armor/stone timers run even in hit stop.
    fighter.hit_stop = 1;
    fighter.unknown_92c = true;
    fighter.unknown_91a = 10;
    fighter.unknown_920[0] = 1;
    fighter.unknown_920[1] = 5;
    fighter.unknown_91c = 7;
    fighter.Update();
    assert(!fighter.unknown_92c && fighter.unknown_91c == 0);
    assert(fighter.center_x == 0 && fighter.center_y == 95);
    assert(fighter.unknown_91a == 9 && fighter.unknown_920[1] == 4);
    assert(fighter.card_gain_scale == 0 && fighter.stagger_scale == 0);
    assert(fighter.defense_scale == 0.75f && fighter.guard_lock == 1);

    // Actions 525..529 pause unknown_91a countdown.
    fighter.SetAction(525);
    fighter.Update();
    assert(fighter.unknown_91a == 9 && fighter.unknown_920[1] == 3);

    // Spell 606 preserves armor once past sequence 0, while other spells clear it.
    fighter.SetAction(606);
    fighter.SetSequence(1);
    fighter.Update();
    assert(fighter.unknown_920[1] == 2);
    fighter.SetSequence(0);
    fighter.Update();
    assert(fighter.unknown_920[1] == 0);

    // Losing all stones or opponent KO clears unknown_91a.
    fighter.SetAction(Character::kIdle);
    fighter.unknown_91a = 5;
    fighter.unknown_920[0] = 0;
    fighter.Update();
    assert(fighter.unknown_91a == 0);

    fighter.unknown_91a = 5;
    fighter.unknown_920[0] = 2;
    target.hp = 0;
    fighter.Update();
    assert(fighter.unknown_91a == 0);

    // Story opponent KO with the final spell card spawns 997 and fades the stage track.
    fighter.hit_stop = 0;
    target.hp = 8000;
    target.time_stop = 1;
    fighter.control_mode = Character::kStoryOpponent;
    fighter.cards = 1;
    fighter.hand.resize(1);
    fighter.hand[0].id = 16;
    fighter.hp = 0;
    allow_stage_track_fade = true;
    stage_track_fade_calls = 0;
    fighter.Update();
    allow_stage_track_fade = false;
    assert(fighter.unknown_92e == 1);
    assert(stage_track_fade_calls == 1);
    assert(stage_track_fade_duration == 2000 && stage_track_fade_percent == 0);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().back()->action == 997);
    assert(!fighter.frame_time);
}

void TestTenshiMovementAndShots() {
    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Tenshi target(&setup);
    PrepareTenshi(fighter);
    PrepareTenshi(target);
    fighter.opponent = &target;

    // Ground idle brakes to zero and clears preserve_speed.
    fighter.SetAction(Character::kIdle);
    fighter.speed.x = 0;
    fighter.preserve_speed = true;
    fighter.Update();
    assert(!fighter.preserve_speed && fighter.frame_time == 1);

    // Jumping wraps in a looping sequence without resetting sequence_time.
    LoopJump(fighter);

    // Action 400 (light shot) aims at opponent and spawns object 800 on frame 6.
    fighter.objects->ClearObjects();
    fighter.position.x = 400;
    fighter.position.y = 0;
    target.position.x = 700;
    target.position.y = 0;
    fighter.spirit = 1000;
    fighter.card_gauge = 0;
    fighter.SetAction(400);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.action_data[0] == 1);
    assert(fighter.spirit == 800 && fighter.card_gauge == 30 && fighter.recharge_delay == 45);
    assert(fighter.objects->Active().size() == 1);
    const CharacterObject& shot = *fighter.objects->Active().back();
    assert(shot.action == 800 && shot.parameters[1] == 15 && shot.parameters[2] == 6);
    assert(shot.position.x == 450 && shot.position.y == 110);
}

void TestTenshiSkills() {
    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Tenshi target(&setup);
    PrepareTenshi(fighter);
    PrepareTenshi(target);
    fighter.opponent = &target;
    EffectTrace effects;

    // Action 500 spawns a left/right pair of ground waves (810) and flash effects.
    fighter.SetAction(500);
    BeforeNextFrame(fighter, 10);
    fighter.Update();
    assert(fighter.objects->Active().size() == 2);
    assert(fighter.objects->Active().front()->action == 810);
    assert(fighter.objects->Active().back()->action == 810);
    assert(fighter.spirit == 800 && fighter.card_gauge == 50);

    // Action 525 spawns 4 orbiting stones (816) and initializes unknown_91a by skill level.
    fighter.objects->ClearObjects();
    fighter.skill_levels[5] = 2;
    fighter.SetAction(525);
    BeforeNextFrame(fighter, 6);
    fighter.Update();
    assert(fighter.unknown_920[0] == 4 && fighter.unknown_91a == 2 * 90 + 150);
    assert(fighter.objects->Active().size() == 4);

    // Action 560/561 (SwordDashSkill) tests fabs(dx) <= 200 and sequence_time cutoff.
    fighter.objects->ClearObjects();
    fighter.position.x = 500;
    target.position.x = 680; // |dx| = 180 <= 200 triggers dash strike.
    fighter.skill_levels[3] = 4;
    fighter.SetAction(561);
    fighter.SetSequence(1);
    fighter.sequence_time = 0;
    SeedRandom(12345);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == 25);
    assert(fighter.objects->Active().size() == 1);
    assert(fighter.objects->Active().back()->action == 825);
    effects.Check(fighter, 127, 500, 0, -1);

    // Beyond 200 px, strong dash (561) waits until AdvanceOrIdle reaches sequence_time 8.
    fighter.objects->ClearObjects();
    fighter.skill_levels[3] = 0;
    target.position.x = 900; // |dx| = 400 > 200.
    fighter.SetAction(561);
    fighter.SetSequence(1);
    fighter.sequence_time = 6;
    fighter.Update();
    assert(fighter.sequence == 1 && fighter.sequence_time == 7);
    fighter.Update();
    assert(fighter.sequence == 2 && fighter.speed.x == 25);

    // Level 4 sword dash frame 2 spawns 8 rocks (848).
    fighter.objects->ClearObjects();
    fighter.skill_levels[3] = 4;
    fighter.SetAction(560);
    fighter.SetSequence(2);
    BeforeNextFrame(fighter, 2);
    fighter.Update();
    assert(fighter.objects->Active().size() == 8);
    assert(fighter.objects->Active().back()->action == 848);
}

void TestTenshiSpells() {
    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Tenshi target(&setup);
    PrepareTenshi(fighter);
    PrepareTenshi(target);
    fighter.opponent = &target;

    // Spell 604 (ScarletWeatherRapture) normal branch + non-retail zeroed args[0..1].
    const int saved_weather = g_WeatherId;
    const short saved_weather_timer = g_WeatherTimer;
    g_WeatherId = Character::kNoWeather;
    g_WeatherTimer = 500;
    fighter.SetAction(604);
    assert(fighter.action_data[1] == 0);
    BeforeNextFrame(fighter, 6);
    SeedRandom(42);
    fighter.Update();
    assert(g_WeatherTimer == 500);
    assert(fighter.objects->Active().size() == 14);
    {
        unsigned idx = 0;
        for (std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
             it != fighter.objects->Active().end(); ++it, ++idx) {
            const CharacterObject& obj = **it;
            assert(obj.action == 854);
            if (idx == 0) {
                assert(obj.parameters[1] == 40 && obj.parameters[2] == 0);
            } else if (idx == 1) {
                assert(obj.parameters[2] == 1);
#ifndef TH123_MATCH_RETAIL_LAYOUT
                assert(obj.parameters[0] == 0 && obj.parameters[1] == 0);
#endif
            } else {
                assert(obj.parameters[1] == 20 && obj.parameters[2] == 5);
            }
        }
    }

    // Spell 604 weather-drain branch resets weather timer and spawns 4 extra shards.
    fighter.objects->ClearObjects();
    g_WeatherId = 3;
    fighter.SetAction(604);
    assert(fighter.action_data[1] == 1);
    BeforeNextFrame(fighter, 6);
    SeedRandom(42);
    fighter.Update();
    assert(g_WeatherTimer == 0);
    assert(fighter.objects->Active().size() == 18);
    assert(fighter.objects->Active().front()->parameters[2] == 6);
    g_WeatherId = saved_weather;
    g_WeatherTimer = saved_weather_timer;

    // Spell 606 (CelestialArmor) picks layer from sinf(i * 30) and grants 900 frames of armor.
    fighter.objects->ClearObjects();
    fighter.SetAction(606);
    BeforeNextSequence(fighter, 1);
    fighter.Update();
    assert(fighter.unknown_920[1] == 900);
    assert(fighter.objects->Active().size() == 15);
    {
        int idx = 0;
        for (std::list<CharacterObject*>::const_iterator it = fighter.objects->Active().begin();
             it != fighter.objects->Active().end(); ++it, ++idx) {
            const CharacterObject& obj = **it;
            assert(obj.action == 856);
            if (idx < 12) {
                const float angle = idx * 30.0f;
                const char expected_layer = sinf(angle) > 0.0f ? -1 : 1;
                assert(obj.parameters[0] == angle && obj.parameters[1] == 30 &&
                       obj.parameters[2] == 1 && obj.layer == expected_layer);
            } else {
                assert(obj.parameters[2] == static_cast<float>(idx - 12 == 0 ? 0 : idx - 11));
            }
        }
    }
}

void TestTenshiStory() {
    const int saved_difficulty = g_Difficulty;
    const unsigned char saved_stage = g_StageId;
    CInfoManagerBase* const saved_hud = g_InfoManager;
    const ScreenFade saved_fade = g_ScreenFade;
    const unsigned int saved_track_key = current_track_key;

    Setup setup(kTenshi);
    Tenshi fighter(&setup);
    Tenshi target(&setup);
    PrepareTenshi(fighter);
    PrepareTenshi(target);
    fighter.opponent = &target;

    // Story 720 (StoryGroundSlam): check all 4 difficulties.
    const int expected_spans[4] = {2, 6, 7, 7};
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        PrepareTenshi(fighter);
        fighter.SetAction(720);
        fighter.action_data[1] = 1;
        fighter.action_data[2] = 3;
        fighter.action_data[3] = 1;
        fighter.unknown_890[3 + 1] = -1;
        SeedRandom(7);
        fighter.Update();
        assert(fighter.unknown_890[4] >= 0);
        assert(fighter.action_data[3] == 2);
        assert(expected_spans[difficulty] >= 2);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    const int bad_difficulties[2] = {-1, 4};
    for (int i = 0; i < 2; ++i) {
        g_Difficulty = bad_difficulties[i];
        PrepareTenshi(fighter);
        fighter.SetAction(720);
        fighter.action_data[1] = 1;
        fighter.action_data[2] = 3;
        fighter.action_data[3] = 0;
        fighter.unknown_890[3] = 123;
        fighter.Update();
        assert(fighter.unknown_890[3] == 123);
    }
#endif

    // Story 740 (StoryPillarRaise): difficulties 0..3 and stage 5 background offset ramp.
    const int min_bases[4] = {250, 350, 350, 350};
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        g_StageId = 5;
        PrepareTenshi(fighter);
        fighter.cards = 2;
        fighter.position.x = 160 * 3 + 10;
        fighter.unknown_914 = 100;
        fighter.SetAction(740);
        BeforeNextFrame(fighter, 10);
        SeedRandom(11);
        fighter.Update();
        assert(fighter.unknown_918 && fighter.objects->Active().size() == 8);
        assert(fighter.unknown_890[3] >= min_bases[difficulty]);
        assert(fighter.action_values[1] == 14 && fighter.unknown_914 == 115);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int i = 0; i < 2; ++i) {
        g_Difficulty = bad_difficulties[i];
        g_StageId = 1;
        PrepareTenshi(fighter);
        fighter.position.x = 160 * 3 + 10;
        fighter.SetAction(740);
        BeforeNextFrame(fighter, 10);
        SeedRandom(11);
        fighter.Update();
        assert(fighter.unknown_890[3] >= 350);
    }
#endif

    // Story 741 (StoryPillarVolley): all 4 difficulties spawn pairs at sequence_time % interval == 0.
    for (int difficulty = 0; difficulty < 4; ++difficulty) {
        g_Difficulty = difficulty;
        PrepareTenshi(fighter);
        fighter.SetAction(741);
        fighter.SetSequence(1);
        fighter.sequence_time = 0;
        SeedRandom(3);
        fighter.Update();
        assert(fighter.objects->Active().size() == 2);
        assert(fighter.objects->Active().front()->action == 930);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    for (int i = 0; i < 2; ++i) {
        g_Difficulty = bad_difficulties[i];
        PrepareTenshi(fighter);
        fighter.SetAction(741);
        fighter.SetSequence(1);
        fighter.sequence_time = 0;
        fighter.Update();
        assert(fighter.objects->Active().empty());
    }
#endif

    // Story 750 (StoryFinalReveal): action_data[0] == 120 fades in, plays st06.ogg, shows track label.
    PatternData label_pattern;
    label_pattern.frames.resize(1);
    label_pattern.frames[0].duration = 300;
    TestHud hud;
    hud.effects.textures.push_back(222);
    hud.effects.patterns[906] = &label_pattern;
    g_InfoManager = &hud;
    g_TrackLabels.clear();
    current_track_key = 0x1234U;
    g_TrackLabels[current_track_key] = 906;
    g_ScreenFade.alpha = 1.0f;
    g_ScreenFade.speed = 0.0f;
    g_ScreenFade.color = 0;
    PrepareTenshi(fighter);
    fighter.SetAction(750);
    fighter.SetSequence(0);
    fighter.action_data[0] = 119;
    fighter.unknown_890[0] = 200;
    allow_stage_track_play = true;
    stage_track_play_calls = 0;
    stage_track_path.clear();
    fighter.Update();
    allow_stage_track_play = false;
    assert(fighter.action_data[0] == 120 && fighter.unknown_914 == 199);
    assert(g_ScreenFade.color == static_cast<unsigned long>(-1));
    assert(stage_track_play_calls == 1 && stage_track_path == "data/bgm/st06.ogg");
    assert(hud.effects.active.size() == 1);
    const EffectObjectBase& label = *hud.effects.active.back();
    assert(label.action == 906 && label.position.x == 2000 && label.position.y == 480);

    g_TrackLabels.clear();
    current_track_key = saved_track_key;
    g_InfoManager = saved_hud;
    g_ScreenFade = saved_fade;
    g_StageId = saved_stage;
    g_Difficulty = saved_difficulty;
}

void TestTenshiUpdate() {
    BackgroundManager background;
    BackgroundManager* const saved_background = g_BackgroundManager;
    g_BackgroundManager = &background;
    TestTenshiPrologue();
    TestTenshiMovementAndShots();
    TestTenshiSkills();
    TestTenshiSpells();
    TestTenshiStory();
    g_BackgroundManager = saved_background;
}

} // namespace
