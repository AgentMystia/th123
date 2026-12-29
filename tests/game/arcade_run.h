#pragma once

#include "game/arcade.h"
#include "game/character_stage.h"
#include "game/scene.h"
#include "game/scene_tasks.h"
#include "game/story_manager.h"
#include "io/game_config.h"

namespace {

int pending_task;

} // namespace

std::map<int, signed char> g_CharacterStages;
std::map<int, signed char> g_CharacterTracks;

int PendingScene() { return pending_task; }
bool RequestScene(int task) {
    assert(task == kLoadOpponent && !pending_task);
    pending_task = task;
    return true;
}

void StoryManager::PrepareOpponent(PlayerInfo*) { assert(false); }
void FadeOutStageTrack(int duration, int delay) {
    assert(duration == 1000 && !delay);
    Trace("fade");
}

PlayerProfile::PlayerProfile() {}
PlayerProfile* Profile(int index) {
    assert(GameMode() == kArcadeMode && index == 1);
    static PlayerProfile cpu;
    return &cpu;
}

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck* deck, int id) {
    assert(deck == &GetMatchSetup()->players[1].deck);
    default_deck_id = id;
    deck->assign(20, static_cast<short>(200 + id));
    return deck;
}

namespace {

class ArcadeBattle : public CBattleManagerArcade {
public:
    virtual void UpdateInputs() { Trace("inputs"); }

    void StepResults() {
        skip_push = true;
        assert(!UpdateResults());
        skip_push = false;
    }
};

void TestArcadeStages(ArcadeBattle& battle, MatchSetup& match) {
    match.players[0].character = kRemilia;
    match.players[0].deck.clear();
    const int indoor[] = { 14, 16, 34 };
    for (int i = 0; i < 3; ++i) {
        match.stage = static_cast<signed char>(indoor[i]);
        battle.ChooseStage(&match);
        assert(match.stage == indoor[i]);
    }
    match.stage = 5;
    SeedRandom(0);
    battle.ChooseStage(&match);
    assert(match.stage == 16);
    match.players[0].deck.push_back(6);
    match.stage = 5;
    battle.ChooseStage(&match);
    assert(match.stage == 5);
}

void TestArcadeLoss(ArcadeBattle& battle) {
    Character& player = *battle.players[0];
    Character& opponent = *battle.players[1];
    battle.SetPhase(battle.kFight);
    player.knocked_out = opponent.knocked_out = true;
    battle.ScoreRound();
    assert(battle.phase == battle.kRoundEnd && battle.round_index == 2);
    assert(player.round_score == 1 && opponent.round_score == 1);
    assert(!player.hold_down && !opponent.hold_down && !pending_task);
    battle.SetPhase(battle.kFight);
    opponent.knocked_out = false;
    battle.ScoreRound();
    assert(player.hold_down && !opponent.hold_down && opponent.round_score == 2);
    assert(battle.phase == battle.kMatchEnd && !battle.rewards);
    assert(system_reward == player.character_id && !pending_task);
    battle.SetPhase(battle.kResults);
    result_status = 1;
    battle.StepResults();
    assert(battle.phase == battle.kResults && !battle.waiting);
    result_status = -1;
    battle.StepResults();
    assert(battle.phase == battle.kExit && !pending_task && battle.remaining.size() == 8);
    assert(paused_battle == &battle && menu_type == 3);
    paused_battle = 0;
    calls.clear();
}

void RunArcade(CharacterManager& actors, bool standalone, unsigned seed, const int* route) {
    Fighter player(0), opponent(1), reserve(1);
    ArcadeBattle battle;
    PatternData pattern;
    FrameHud hud;
    WeatherManager sky;
    g_BattleManager = &battle;
    g_WeatherManager = &sky;
    sky.weather = Character::kNoWeather;
    sky.current_sky = -1;
    for (int i = 0; i < kPlayableCharacters; ++i)
        sky.skies[i + 1].assign(22, -1);
    SetUpHudEffects(hud, pattern);
    available_fighters[0] = &player;
    available_fighters[1] = &opponent;
    available_fighters[2] = &reserve;
    for (int i = 0; i < actors.kSlots; ++i) {
        actors.slots[i] = 0;
        actors.active[i] = false;
    }
    MatchSetup& match = *GetMatchSetup();
    TestArcadeStages(battle, match);
    match.players[0].deck.clear();
    match.players[0].character = kAlice;
    match.players[0].player_index = 0;
    match.players[1].player_index = 1;
    match.players[0].controller = match.players[1].controller = 0;
    match.players[0].control_mode = match.players[1].control_mode = 1;
    match.seed = 123;
    match.difficulty = 2;
    SetStandalone(standalone);
    SeedRandom(seed);
    battle.Load(&match);
    calls.clear();
    if (!route)
        TestArcadeLoss(battle);
    int initial = random_rewards;
    int extra = 0;
    for (int i = 0; route && i < 9; ++i) {
        assert(battle.match_number == i + 1 && battle.remaining.size() == 8 - i);
        assert(battle.players[1]->character_id == route[i] && default_deck_id == route[i]);
        assert(match.stage == route[i] + 1 && g_StageId == match.stage);
        assert(match.music == route[i] + 20);
        assert(match.players[1].palette == (route[i] == kAlice));
        assert(match.players[1].deck.front() == 200 + route[i]);
        assert(!battle.round_index && !battle.waiting && !pending_task);
        assert(actors.roster.size() == 2 && actors.roster[1] == battle.players[1]);
        assert(!battle.players[1]->hold_down && !player.hold_down);
        battle.SetPhase(battle.kFight);
        player.round_score = 1;
        battle.players[1]->round_score = i % 2;
        battle.players[1]->knocked_out = true;
        system_reward = -1;
        battle.ScoreRound();
        assert(battle.phase == battle.kMatchEnd && battle.players[1]->hold_down);
        assert(system_reward == route[i]);
        extra += i % 2 ? 1 : 2;
        assert(battle.rewards == extra && battle.round_index == 2);
        battle.SetPhase(battle.kResults);
        result_status = 0;
        calls.clear();
        battle.StepResults();
        if (i == 8) {
            assert(battle.phase == battle.kExit && menu_type == 3 && paused_battle == &battle);
            assert(!pending_task && random_rewards == initial + extra);
            paused_battle = 0;
            calls.clear();
            break;
        }
        assert(battle.waiting && g_ScreenFade.speed > 0 && pending_task == kLoadOpponent);
        assert(match.players[1].character == route[i + 1]);
        assert(g_StageId == route[i] + 1 && match.stage == route[i + 1] + 1);
        calls.clear();
        // Neither the fade alone nor an unfinished scene task may swap slots.
        assert(!battle.UpdateResults() && battle.waiting);
        g_ScreenFade.speed = 0;
        assert(!battle.UpdateResults() && battle.waiting);
        Expect("");
        available_fighters[2] = i % 2 ? &opponent : &reserve;
        LoadOpponent();
        pending_task = 0;
        assert(actors.slots[2] == available_fighters[2]);
        assert(!battle.UpdateResults());
        assert(battle.players[1] == available_fighters[2]);
        assert(!actors.slots[2] && g_ScreenFade.speed < 0);
        calls.clear();
    }
    actors.roster.clear();
    actors.retired.clear();
    for (int i = 0; i < actors.kSlots; ++i) {
        actors.slots[i] = available_fighters[i] = 0;
        actors.active[i] = false;
    }
    g_WeatherManager = 0;
}

void TestArcade(CharacterManager& actors) {
    CInfoManagerBase* previous_hud = g_InfoManager;
    CBattleManagerBase* previous_battle = g_BattleManager;
    g_GameMode = kArcadeMode;
    g_ReplayMode = 0;
    available = "common";
    for (int i = 0; i < kPlayableCharacters; ++i) {
        g_CharacterNames[i] = i == kAlice ? "north" : "south";
        g_CharacterStages[i] = static_cast<signed char>(i + 1);
        g_CharacterTracks[i] = static_cast<signed char>(i + 20);
    }
    // Expected draws from an independent MT19937 with the game's quotient rule.
    const int base[] = { 4, 15, 16, 17, 1, 3, 0, 18, 19 };
    const int first[] = { 0, 5, 10, 7, 6, 1, 3, 18, 19 };
    const int second[] = { 6, 2, 0, 17, 10, 16, 5, 13, 14 };
    const int third[] = { 7, 10, 12, 16, 6, 15, 4, 8, 9 };
    RunArcade(actors, true, 0, base);
    RunArcade(actors, false, 9, first);
    RunArcade(actors, false, 2, second);
    RunArcade(actors, false, 0, third);
    RunArcade(actors, true, 0, 0);
    g_InfoManager = previous_hud;
    g_BattleManager = previous_battle;
    g_GameMode = kVersusPlayerMode;
}

} // namespace
