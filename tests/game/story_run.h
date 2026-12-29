#pragma once

#include "game/battle_loader.h"
#include "game/save_replay.h"

namespace {

int story_saves;
int story_starts;
int story_resets;
int adjustments[3];

} // namespace

void GameProgress::CompleteStory(int, int) { assert(false); }
void SaveCurrentReplay() { ++story_saves; }
CInputManager* PlayerInput(int slot) {
    assert(slot == 0);
    return MenuInput();
}

bool __fastcall TextResource::Open(const char* path) {
    assert(strcmp(path, "data/csv/north/story.csv") == 0);
    static const char data[] =
        "2\n"
        "1,south,3\n"
        "10,11,12,13,4\n"
        "20,21,22,23,15\n"
        "40,41,42,43,2\n"
        "2,south,1\n"
        "30,31,32,33,2\n";
    size = sizeof(data) - 1;
    text = new char[size + 1];
    memcpy(text, data, size + 1);
    return true;
}

CMenuContinue::CMenuContinue(CBattleManagerStory* battle) {
    paused_battle = battle;
    menu_type = 4;
}
CMenuContinue::~CMenuContinue() {}
bool CMenuContinue::Update() { assert(false); return false; }
void CMenuContinue::Draw() { assert(false); }

void CScenarioData::Start() { ++story_starts; }
void CScenarioData::ResetState() { ++story_resets; }
void ScenarioResults::Adjust(int first, int second, int third) {
    adjustments[0] = first;
    adjustments[1] = second;
    adjustments[2] = third;
}

namespace {

void TestBattleFactories() {
    CInfoManagerBase* previous_hud = g_InfoManager;
    CBattleManagerBase* previous_battle = g_BattleManager;
    g_InfoManager = 0;
    g_BattleManager = 0;
    typedef void (*Factory)();
    Factory create[] = {
        CreateVersusManagers, CreateArcadeManagers, CreateScenarioManagers, CreateStoryManagers
    };
    for (int i = 0; i < 4; ++i) {
        create[i]();
        assert(g_BattleManager && g_InfoManager);
        assert((g_StoryManager != 0) == (i == 3));
        assert((dynamic_cast<CInfoManagerStory*>(g_InfoManager) != 0) == (i >= 2));
        assert((dynamic_cast<CBattleManagerStory*>(g_BattleManager) != 0) == (i >= 2));
        assert((dynamic_cast<CBattleManagerArcade*>(g_BattleManager) != 0) == (i == 1));
        DestroyBattleManagers();
        assert(!g_BattleManager && !g_InfoManager && !g_StoryManager);
        DestroyBattleManagers();
        Expect(i == 3 ? "reset" : "");
    }
    g_BattleManager = previous_battle;
    g_InfoManager = previous_hud;
}

void TestContinue(CBattleManagerStory& battle, StoryManager& story) {
    Character& player = *battle.players[0];
    Character& boss = *battle.players[1];
    battle.SetPhase(battle.kFight);
    player.round_score = 0;
    player.knocked_out = battle.kStoryKnockout;
    boss.knocked_out = 0;
    battle.ScoreRound();
    assert(player.hold_down && battle.phase == battle.kMatchEnd);
    assert(story.pending.empty() && battle.transition == 2);
    battle.SetPhase(battle.kResults);
    assert(labels.back() == "Lose");
    result_status = 0;
    assert(!battle.Update() && battle.phase == battle.kExit);
    assert(paused_battle == &battle && menu_type == 4);
    assert(battle.UpdateExit() == 1);
    paused_battle = 0;
    battle.continued = true;
    --battle.remaining_continues;
    g_GroundHeight[42] = 51;
    battle.outcome = 5;
    battle.fight_ready = 1;
    battle.RestartAfterContinue();
    assert(!ReplayMode() && battle.continued && battle.remaining_continues == 2);
    assert(battle.phase == battle.kRoundStart && player.round_score == 3);
    assert(!battle.outcome && !battle.fight_ready && !g_GroundHeight[42]);
    assert(!battle.phase_frame && !g_BattleFrame && story_resets == 1);
    assert(story.pending == story.phases && labels.back() == "Continue");
    assert(!random_rewards && reward_trace.empty());
    assert(!player.knocked_out && !player.hold_down && boss.hp == 3200);

    // The three alternate transition codes turn a last-life loss into
    // the timeout branch and bypass the continue menu.
    for (int phase = 3; phase <= 5; ++phase) {
        story.pending.push_front(phase);
        player.round_score = 0;
        player.knocked_out = battle.kStoryKnockout;
        battle.ScoreRound();
        assert(player.knocked_out == battle.kTimeout && battle.transition == phase);
        battle.SetPhase(battle.kResults);
        assert(labels.back() == "Timeout" && battle.Update() == 3);
    }
    player.knocked_out = battle.kStoryKnockout;
    g_StageId = 6;
    battle.remaining_continues = 0;
    battle.SetPhase(battle.kResults);
    assert(battle.phase == battle.kExit && menu_type == 3 && paused_battle == &battle);
    paused_battle = 0;
    g_StageId = 5;
}

void TestStoryRanks(CBattleManagerStory& battle) {
    const int hits[] = { 0, 1, 2500, 2501, 5000, 5001 };
    const int expected[] = { 0, -1, -1, -2, -2, -3 };
    for (int i = 0; i < 6; ++i) {
        battle.SetPhase(battle.kIntro);
        battle.SetPhase(battle.kFight);
        battle.players[0]->accumulated_damage = hits[i];
        battle.players[1]->knocked_out = battle.kTimeout;
        battle.ScoreRound();
        assert(battle.phase == battle.kMatchEnd && !pending_task);
        assert(adjustments[0] == expected[i]);
        battle.SetPhase(battle.kResults);
        assert(labels.back() == "Timeout" && battle.Update() == 3);
    }
}

void TestScenarioExit(CBattleManagerStory& battle) {
    g_GameMode = kScenarioMode;
    g_StoryManager = 0;
    battle.players[0]->hold_down = false;
    battle.players[0]->knocked_out = 0;
    battle.players[1]->knocked_out = battle.kStoryKnockout;
    battle.phase_frame = 301;
    battle.phase = battle.kMatchEnd;
    g_ReplayMode = 2;
    assert(battle.UpdateMatchEnd() == 2 && !story_saves);
    g_ReplayMode = 0;
    for (int mode = 0; mode < 5; ++mode) {
        GetGameConfig()->replay_save_mode = static_cast<signed char>(mode);
        int saves = story_saves;
        assert(battle.UpdateMatchEnd() == (mode == 4 ? 0 : 2));
        assert(story_saves == saves + (mode < 2));
    }
    assert(menu_type == 3 && paused_battle == &battle);
    paused_battle = 0;
}

class StoryHud : public CInfoManagerStory {
public:
    StoryHud() : cue(false) {}

    virtual void Update() {
        CInfoManagerStory::Update();
        if (cue)
            g_BattleManager->fight_ready = 1;
    }

    bool cue;
};

void TestStoryBattle(CharacterManager& actors, FrameEffects& effects) {
    CInfoManagerBase* previous_hud = g_InfoManager;
    CBattleManagerBase* previous_battle = g_BattleManager;
    Fighter player(0), boss(1), reserve(1);
    CBattleManagerStory battle;
    PatternData pattern;
    StoryHud hud;
    StoryManager story;
    WeatherManager sky;
    g_StoryManager = &story;
    g_BattleManager = &battle;
    g_WeatherManager = &sky;
    g_StageId = 5;
    sky.skies[5].assign(22, -1);
    SetUpHudEffects(hud, pattern);
    available_fighters[0] = &player;
    available_fighters[1] = &boss;
    available_fighters[2] = &reserve;
    g_CharacterNames.clear();
    g_CharacterNames[kAlice] = "north";
    g_CharacterNames[kYukari] = "south";
    controls.Clear();
    memset(pressed, 0, sizeof(pressed));
    BattleController device;
    CInputManagerEx source;
    source.Clear();
    source.playback = true;
    device.manager = &source;
    device.control_option = 0;
    MatchSetup& match = *GetMatchSetup();
    match.difficulty = 2;
    match.seed = 123;
    match.players[0].character = kAlice;
    match.players[0].controller = &device;
    match.players[0].player_index = 0;
    match.players[0].control_mode = 1;
    match.players[1].controller = 0;
    match.players[1].player_index = 1;
    match.players[1].control_mode = Character::kStoryOpponent;
    g_GameMode = kStoryMode;
    g_ReplayMode = 0;
    battle.Load(&match);
    Replay& replay = *CurrentReplay();
    assert(battle.info == &hud && battle.phase == battle.kIntro);
    assert(story.input == MenuInput() && story.sequence == 1 && story.count == 2);
    assert(story_starts == 1 && script_path == "data/scenario/north/000.txt");
    assert(ReplayMode() == 1 && replay.rounds.size() == 2 && replay.current == &replay.rounds[0]);
    assert(replay.current->deck[1] == match.players[1].deck && boss.cards == 3);
    assert(boss.hand[0].id == 12 && boss.hp == 1200 && boss.hand[1].id == 22);
    assert(!battle.continued && battle.remaining_continues == 3 && player.round_score == 3);

    result_status = 0;
    skip_push = true;
    assert(!battle.Update() && battle.phase == battle.kRoundStart);
    skip_push = false;
    assert(!battle.phase_frame && !g_WeatherTimer && replay.current->inputs.empty());
    hud.cue = true;
    source.input = 0x11;
    assert(!battle.Update() && battle.phase == battle.kFight);
    hud.cue = false;
    assert(replay.current->inputs.size() == 1 && replay.current->inputs.front() == 0x11);
    assert(!player.input.buttons[0] && !player.input.horizontal);
    g_WeatherTimer = 900;
    assert(!battle.Update() && !g_WeatherTimer);
    assert(boss.decoded == 2 && player.decoded == 2 && player.input.buttons[0] == 2);

    battle.KnockOut(&player);
    assert(player.knocked_out == battle.kStoryKnockout && effects.story_effect == 67);
    battle.ScoreRound();
    assert(battle.phase == battle.kRoundEnd && battle.player_down && player.round_score == 2);
    assert(!player.round_ready && boss.round_ready && battle.transition == 0);
    player.knocked_out = 0;
    player.round_ready = true;
    assert(!battle.Update() && battle.phase == battle.kFight);

    // Losing a life during a timed card cancels its capture even if the
    // opponent's capture flag is still set when the card is cleared.
    boss.story_card_captured = true;
    boss.story_time = 0;
    battle.KnockOut(&boss);
    assert(boss.knocked_out == battle.kStoryKnockout && effects.story_effect == 64);
    battle.ScoreRound();
    assert(battle.phase == battle.kRoundEnd && battle.transition == 4);
    assert(battle.time_score == -1 && battle.card_score == -1 && !battle.player_down);
    assert(boss.cards == 2 && boss.max_hp == 2200 && !boss.story_card_captured);
    assert(story.pending.size() == 2 && story.pending.front() == 15);
    unsigned samples = replay.current->inputs.size();
    for (int i = 1; i <= 120; ++i) {
        assert(!battle.Update());
        assert(replay.current->inputs.size() == samples + i / 4);
    }
    boss.knocked_out = 0;
    boss.round_ready = true;
    assert(!battle.Update() && battle.phase == battle.kFight);

    // A script intermission suspends input recording until the dialogue ends.
    battle.KnockOut(&boss);
    battle.ScoreRound();
    assert(battle.phase == battle.kDialogue && battle.transition == 15);
    assert(labels.back() == "Intermission15" && boss.cards == 1 && boss.max_hp == 4200);
    assert(story.pending.size() == 1 && story.pending.front() == 2);
    samples = replay.current->inputs.size();
    result_status = 1;
    assert(!battle.Update() && battle.phase == battle.kDialogue);
    result_status = 0;
    boss.knocked_out = 0;
    assert(!battle.Update() && battle.phase == battle.kFight);
    assert(replay.current->inputs.size() == samples);

    player.accumulated_damage = 2501;
    player.hp = 300;
    battle.KnockOut(&boss);
    assert(effects.story_effect == 66 && random_rewards == 1);
    battle.ScoreRound();
    assert(battle.phase == battle.kMatchEnd && boss.hold_down && pending_task == kLoadOpponent);
    assert(adjustments[0] == -2 && adjustments[1] == -1 && adjustments[2] == -3);
    assert(reward_trace == "S8");
    LoadOpponent();
    pending_task = 0;
    assert(actors.slots[2] == &reserve && !actors.active[2]);
    assert(match.players[1].deck.size() == 1 && match.players[1].deck.front() == 32);
    battle.phase_frame = 299;
    assert(!battle.Update() && battle.phase == battle.kMatchEnd);
    assert(!battle.Update() && battle.phase == battle.kResults && labels.back() == "Win");
    assert(!battle.Update() && battle.phase == battle.kIntro);
    assert(story_starts == 2 && story.sequence == 2);
    assert(script_path == "data/scenario/north/001.txt");
    assert(replay.current == &replay.rounds[1] && replay.current->deck[1].front() == 32);
    assert(hud.opponent.player == &reserve && hud.opponent.hp == 3200);
    assert(player.opponent == &reserve && reserve.opponent == &player);
    assert(player.hp == player.max_hp);
    assert(g_Camera.fighter_x[1] == &reserve.position.x && !actors.slots[2]);
    assert(!battle.player_down && !battle.time_score && !battle.card_score);
    assert(!battle.damage_penalty && !player.accumulated_damage && player.round_score == 2);

    TestStoryRanks(battle);
    TestContinue(battle, story);
    battle.Reset();
    TestScenarioExit(battle);
    actors.Reset();
    actors.retired.clear();
    memset(available_fighters, 0, sizeof(available_fighters));
    match.players[0].controller = 0;
    replay.sources[0] = 0;
    g_StoryManager = 0;
    g_BattleManager = previous_battle;
    g_InfoManager = previous_hud;
    g_WeatherManager = 0;
    g_GameMode = kVersusPlayerMode;
    g_ReplayMode = 0;
    calls.clear();
}

} // namespace
