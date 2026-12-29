#include "versus_fixture.h"
#include "versus_dispatch.h"
#include "battle_hits.h"
#include "battle_projectiles.h"
#include "versus_setup.h"
#include "arcade_run.h"
#include "story_run.h"
#include "battle_push.h"
#include "battle_geometry.h"

namespace {

void FillInputs(Character* player) {
    player->input.horizontal = player->buffered.horizontal = 8;
    player->input.vertical = player->buffered.vertical = -3;
    for (int i = 0; i < 6; ++i) {
        player->input.buttons[i] = i + 1;
        player->buffered.buttons[i] = i + 10;
        player->released[i] = i + 20;
    }
    player->movement_commands = 3;
    player->skill_commands = 7;
}

void CheckCleared(const CBattleManager& battle, bool all) {
    for (int side = 0; side < 2; ++side) {
        const Character& player = *battle.players[side];
        assert(player.input.horizontal == (all ? 0 : 8));
        assert(player.buffered.horizontal == player.input.horizontal);
        assert(player.input.vertical == (all ? 0 : -3));
        assert(player.buffered.vertical == player.input.vertical);
        for (unsigned int i = 0; i < 6; ++i) {
            bool keep = !all && (i == 3 || i == 4);
            assert(player.input.buttons[i] == (keep ? i + 1 : 0));
            assert(player.buffered.buttons[i] == (keep ? i + 10 : 0));
            assert(player.released[i] == (keep ? i + 20 : 0));
        }
        assert(player.movement_commands == (all ? 0u : 3u));
        assert(player.skill_commands == 0);
    }
}

void TestAdvance(CBattleManager& battle) {
    g_GameMode = kArcadeMode;
    g_BattleFrame = ~0u;
    g_BackgroundManager->visibility_delta = 12;
    battle.AdvanceFrame();
    Expect("frame practice effects background");
    assert(!g_BattleFrame && g_BackgroundManager->visibility_delta == 12);

    for (int i = 0; i < 2; ++i) {
        g_GameMode = i ? kClientMode : kHostMode;
        battle.players[i]->background_time = 1;
        g_BackgroundManager->visibility_delta = 1;
        battle.AdvanceFrame();
        Expect("frame effects background");
        assert(g_BackgroundManager->visibility_delta == -10);
        battle.players[i]->background_time = 0;
    }
    assert(g_BattleFrame == 2);
    g_GameMode = kArcadeMode;
}

void TestIntroAndFight(CBattleManager& battle, FrameHud& hud) {
    battle.phase = battle.kIntro;
    battle.phase_frame = 59;
    // Run the full dispatcher across both phase boundaries.
    assert(!battle.Update() && battle.phase_frame == 60);
    Expect("actors advance frame practice effects background hud");
    assert(!battle.Update() && battle.phase_frame == 61);
    Expect("actors advance frame practice effects background hud start phase");
    assert(battle.phase == battle.kRoundStart);

    FillInputs(battle.players[0]);
    FillInputs(battle.players[1]);
    battle.fight_ready = 1;
    assert(!battle.Update());
    Expect("inputs actors advance frame practice effects background hud");
    CheckCleared(battle, false);
    assert(!battle.fight_ready && battle.phase == battle.kRoundStart);

    hud.cue = true;
    assert(!battle.Update());
    Expect("inputs actors advance frame practice effects background hud phase");
    assert(battle.fight_ready && battle.phase == battle.kFight);
    hud.cue = false;
    const float previous = g_Camera.position.x;
    battle.players[0]->position.x += 60;
    assert(!battle.Update());
    Expect("inputs actors hits advance frame practice effects background hud score");
    assert(g_Camera.target.x == 670 && g_Camera.position.x > previous);
}

void TestScoring(CBattleManager& battle) {
    Character& left = *battle.players[0];
    Character& right = *battle.players[1];
    g_GameMode = kPracticeMode;
    battle.KnockOut(&left);
    assert(!left.knocked_out);
    g_GameMode = kVersusPlayerMode;

    // Exhaust the four initial scores and all four knockout combinations.
    for (int score = 0; score < 4; ++score) {
        for (int mask = 0; mask < 4; ++mask) {
            battle.phase = battle.kFight;
            left.round_score = score & 1;
            right.round_score = score >> 1;
            battle.round_index = left.round_score + right.round_score;
            left.knocked_out = right.knocked_out = false;
            left.hold_down = right.hold_down = false;
            if (mask & 1)
                battle.KnockOut(&left);
            if (mask & 2)
                battle.KnockOut(&right);
            battle.ScoreRound();

            int a = (score & 1) + (mask >> 1);
            int b = (score >> 1) + (mask & 1);
            // Double knockouts tied at two force one more round at 1-1.
            if (a == 2 && b == 2)
                a = b = 1;
            bool over = a == 2 || b == 2;
            assert(left.round_score == a && right.round_score == b);
            assert(left.hold_down == (b == 2) && right.hold_down == (a == 2));
            assert(battle.round_index == (over ? 2 : a + b));
            int expected = over ? battle.kMatchEnd : battle.kRoundEnd;
            assert(battle.phase == (mask ? expected : battle.kFight));
            Expect(mask ? "score phase" : "score");
        }
    }
}

void TestWeather(CBattleManager& battle) {
    CInfoManagerBase* previous = g_InfoManager;
    PatternData pattern;
    FrameHud weather_hud;
    WeatherManager sky;
    g_WeatherManager = &sky;
    assert(g_InfoManager == &weather_hud);
    sky.weather = 3;
    sky.current_sky = -1;
    sky.skies[g_StageId].assign(22, -1);
    SetUpHudEffects(weather_hud, pattern);
    SeedRandom(123);
    g_WeatherId = 3;
    g_ForecastId = 21;
    g_WeatherTimer = 1;
    g_BattleFrame = 1;
    battle.phase = battle.kRoundEnd;
    battle.AdvanceFrame();
    Expect("frame practice effects background");
    assert(g_WeatherTimer == 1 && g_BattleFrame == 2);

    battle.phase = battle.kFight;
    battle.AdvanceFrame();
    Expect("frame practice effects background");
    assert(g_WeatherTimer == 1 && g_BattleFrame == 3);
    battle.AdvanceFrame();
    Expect("frame practice effects background");
    assert(!g_WeatherTimer && g_WeatherId == 21);
    battle.AdvanceFrame();
    Expect("frame practice effects background");
    assert(g_WeatherTimer == 1 && g_ForecastId == 13);
    assert(weather_hud.effects.active.back()->action == 234);

    for (int weather = 0; weather < 20; ++weather) {
        g_WeatherId = 21;
        g_ForecastId = weather;
        g_WeatherTimer = 997;
        battle.AdvanceFrame();
        Expect("frame practice effects background");
        assert(g_WeatherTimer == 998 && g_WeatherId == 21);
        SeedRandom(123);
        battle.AdvanceFrame();
        Expect("frame practice effects background");
        int actual = weather == Character::kRandomWeather ? 13 : weather;
        int expected = 999;
        if (actual == 5 || actual == 10)
            expected = 499;
        if (actual == 8 || actual == 12 || actual == 13)
            expected = 749;
        assert(g_WeatherId == actual && g_WeatherTimer == expected);
        assert(sky.weather == weather && g_VisibleWeather == weather && capture.sound == 53);
        assert(weather_hud.effects.active.back()->action == 102 + 10 * weather);
    }
    g_WeatherManager = 0;
    g_InfoManager = previous;
}

void TestAttachedBalloon(DialogueWindow& window, Character& actor) {
    // Use the real roster lookup and camera transform. The left piece's
    // origin measures the displacement between the box and the moving tail.
    g_CharacterManager->slots[3] = &actor;
    g_Camera.offset.x = 10;
    g_Camera.offset.y = 12;
    g_Camera.scale = 2;
    actor.position.y = 20;
    window.left_width = window.right_width = window.center_width = 20;
    window.loop_height = 32;
    window.textures[DialogueWindow::kLoop] = 3;
    DialogueLine line;
    line.tail = 1;
    line.character_slot = 3;
    line.opening_frames = 5;
    line.x = -20;
    line.y = 80;
    line.width = line.target_width = 120;
    const SpriteTransform& left = window.sprites[DialogueWindow::kLeft].transform;
    actor.position.x = 170;
    window.DrawLine(line);
    assert(capture.translate_x == 272 && capture.translate_y == 140);
    assert(left.origin.x == 80 && left.origin.y == 32 && left.scale.x == 0.5f);

    line.opening_frames = 0;
    actor.position.x = 16;
    window.DrawLine(line);
    assert(capture.translate_x == 48 && left.origin.x == 32 && left.scale.x == 1);
    actor.position.x = 330;
    window.DrawLine(line);
    assert(capture.translate_x == 496 && left.origin.x == 108);

    line.width = line.target_width = 660;
    window.DrawLine(line);
    assert(capture.translate_x == 2 && left.origin.x == 602);
    actor.position.x = 16;
    window.DrawLine(line);
    assert(capture.translate_x == 2 && left.origin.x == 78);
    g_CharacterManager->slots[3] = 0;
}

void TestSlowMotion(CBattleManager& battle) {
    battle.phase = battle.kRoundEnd;
    FillInputs(battle.players[0]);
    FillInputs(battle.players[1]);
    battle.phase_frame = 119;
    assert(!battle.UpdateRoundEnd());
    Expect("frame practice effects background hud");
    ++battle.phase_frame;
    assert(!battle.UpdateRoundEnd());
    Expect("inputs actors hits advance frame practice effects background hud");
    assert(battle.players[1]->skill_commands == 7);
    ++battle.phase_frame;
    battle.players[0]->round_ready = true;
    assert(!battle.UpdateRoundEnd());
    Expect("inputs actors hits advance frame practice effects background hud");
    CheckCleared(battle, false);
    battle.players[1]->round_ready = true;
    assert(!battle.UpdateRoundEnd());
    Expect("inputs actors advance frame practice effects background hud phase");
    assert(battle.phase == battle.kRoundStart);

    FillInputs(battle.players[0]);
    FillInputs(battle.players[1]);
    battle.phase = battle.kMatchEnd;
    battle.phase_frame = 179;
    assert(!battle.UpdateMatchEnd());
    Expect("frame practice effects background hud");
    assert(battle.players[0]->skill_commands == 7);
    ++battle.phase_frame;
    assert(!battle.UpdateMatchEnd());
    Expect("inputs actors hits advance frame practice effects background hud");
    CheckCleared(battle, true);
    battle.phase_frame = 360;
    assert(!battle.UpdateMatchEnd());
    Expect("inputs actors hits advance frame practice effects background hud");
    SetReplayMode(2);
    ++battle.phase_frame;
    assert(battle.UpdateMatchEnd() == 2);
    Expect("inputs actors hits advance frame practice effects background hud");
    assert(battle.phase == battle.kMatchEnd);
    SetReplayMode(0);
    assert(!battle.UpdateMatchEnd());
    Expect("inputs actors hits advance frame practice effects background hud phase");
    assert(battle.phase == battle.kResults);
}

void TestResults(CBattleManager& battle, FrameHud& hud) {
    battle.Reset();
    Expect("reset");
    result_status = 1;
    hud.slide_time = 29;
    assert(!battle.UpdateResults() && hud.slide_time == 30);
    Expect("inputs results actors advance frame practice effects background hud");
    for (int i = 0; i >= -1; --i) {
        result_status = static_cast<signed char>(i);
        assert(!battle.UpdateResults() && hud.slide_time == 30);
        Expect("inputs results phase actors advance frame practice effects background hud");
        assert(battle.phase == battle.kExit && battle.UpdateExit() == 1);
    }

    const std::string world =
        "clear back shadows middle objects:-2 cut-ins trails effects:-1 objects:-1 "
        "fighters front objects:1 objects:2 effects:1 objects:3 hud fps";
    for (int phase = 0; phase <= 8; ++phase) {
        battle.phase = phase;
        battle.Draw();
        Expect((phase == 6 || phase == 7) ? (world + " results").c_str() : world.c_str());
    }
}

void TestContacts(CBattleManager& battle, FrameEffects& effects, FrameHud& hud) {
    Character& left = *battle.players[0];
    Character& right = *battle.players[1];
    left.combo_hits = 8;
    left.combo_damage = 955;
    left.combo_rate = 0.25f;
    left.combo_limit = 21;
    left.combo_flags = 7;
    right.hp = 2400;
    right.previous_hp = 3000;
    right.limit = 100;
    hud.combos[0].hits = 8;
    hud.combos[1].hits = 12;
    battle.ResetCombo(&left, &right);
    assert(!left.combo_hits && !left.combo_damage && left.combo_rate == 1.0f);
    assert(!left.combo_limit && !left.combo_flags && !right.limit && right.previous_hp == 2400);
    assert(!hud.combos[0].hits && hud.combos[1].hits == 12);

    // Mirroring swaps the two horizontal limits. Vertical offsets use
    // the battle coordinate system, where a larger y means a higher actor.
    const Box local = { -20, -15, 50, 25 };
    FloatBox a, b;
    left.position.x = 300.25f;
    left.position.y = 15.5f;
    right.position.x = 365.5f;
    right.position.y = 4;
    battle.WorldBox(&left, local, a);
    battle.WorldBox(&right, local, b);
    assert(a.x1 == 280.25f && a.x2 == 350.25f && a.y1 == -30.5f && a.y2 == 9.5f);
    assert(b.x1 == 315.5f && b.x2 == 385.5f && b.y1 == -19 && b.y2 == 21);
    battle.ResetOverlap();
    assert(battle.Intersect(a, b));
    assert(battle.overlap.x1 == 315 && battle.overlap.x2 == 350);
    assert(battle.overlap.y1 == -19 && battle.overlap.y2 == 9);
    battle.CreateContactEffect(81, -1);
    Expect("contact");
    assert(effects.contact_x == 332.5f && effects.contact_y == 5);

    const Box rotated = { 18, 7, 5, 11 };
    const BoxEdges edges = { 0, -4, 0, 9 };
    const Box other = { 0, -2, 16, 20 };
    battle.ResetOverlap();
    battle.IncludeOverlap(rotated, edges, other);
    assert(battle.overlap.x1 == 5 && battle.overlap.x2 == 16);
    assert(battle.overlap.y1 == 3 && battle.overlap.y2 == 16);
    const BoxEdges more = { 0, -2, 0, 10 };
    battle.ResetOverlap();
    battle.IncludeOverlap(rotated, edges, other, more);
    assert(battle.overlap.y1 == 3 && battle.overlap.y2 == 8);

    // This branch uses the sign bit. Touching at +0.0 and -0.0 are distinct.
    FloatBox l = { -1, -1, 0, 1 };
    FloatBox r = { 0, -1, 1, 1 };
    battle.ResetOverlap();
    assert(!battle.Intersect(l, r));
    assert(battle.overlap.x1 == -10000 && battle.overlap.x2 == 10000);
    const unsigned negative_zero = 0x80000000u;
    memcpy(&r.x1, &negative_zero, sizeof(r.x1));
    assert(battle.Intersect(l, r));
    assert(battle.overlap.x1 == 0 && battle.overlap.x2 == 0);
}

} // namespace

int main() {
    Fighter left(0), right(1);
    TracedBattle battle;
    CharacterManager actors;
    PracticeSettings practice;
    BackgroundManager stage;
    FrameEffects effects;
    FrameHud hud;
    g_BattleManager = &battle;
    g_CharacterManager = &actors;
    g_PracticeSettings = &practice;
    g_BackgroundManager = &stage;
    g_EffectManager = &effects;
    battle.players[0] = &left;
    battle.players[1] = &right;
    g_Camera.Initialize(&left.position.x, &left.position.y, &right.position.x, &right.position.y);

    battle.phase = battle.kIntro;
    battle.round_index = 0;
    g_WeatherTimer = 500;
    TestAdvance(battle);
    TestIntroAndFight(battle, hud);
    TestSlowMotion(battle);
    TestResults(battle, hud);
    TestContacts(battle, effects, hud);
    TestRotatedBoxes(battle);
    TestBoxPairs(battle);
    TestDirectDamage(battle);
    TestDispatch();
    TestScoring(battle);
    TestWeather(battle);
    TestAttachedBalloon(battle.results.window, left);
    TestBattleSetup(actors, practice);
    TestArcade(actors);
    TestBattleFactories();
    TestStoryBattle(actors, effects);
    Expect("reset");
    TestPush();
    TestAttackResolution();
    assert(calls.empty());
    return 0;
}
