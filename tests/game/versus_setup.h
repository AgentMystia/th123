#pragma once

#include "battle/match_setup.h"
#include "core/character_name.h"
#include "effects/stage_weather.h"
#include "input/progress.h"

#pragma comment(lib, "imagehlp.lib")

namespace {

// Capture the arguments at the script, progress and stage boundaries. The
// manager still chooses the winning script, both portraits and the dialogue.
Fighter* available_fighters[CharacterManager::kSlots];
int random_rewards;
int system_reward;
int default_deck_id;
std::string reward_trace;
std::string script_path;
std::string winner, loser;
int winner_slot, loser_slot;
std::string available;
std::vector<std::string> labels;

} // namespace

int g_StageWeather;
unsigned int g_StageWeatherFrame;

GameProgress* GetGameProgress() {
    static GameProgress progress;
    return &progress;
}
void GameProgress::RecordStoryCard(int, int, int) { assert(false); }
void GameProgress::CompleteStoryCard(int, int, int, int) { assert(false); }
void GameProgress::ClearRewards() {
    random_rewards = 0;
    reward_trace.clear();
    Trace("rewards");
}
bool GameProgress::QueueRandomReward() {
    ++random_rewards;
    return true;
}
bool GameProgress::QueueSystemReward(int id) {
    if (GameMode() == kArcadeMode) {
        system_reward = id;
        return true;
    }
    assert(id == 3 || id == 8);
    reward_trace += id == 3 ? "S3" : "S8";
    return true;
}
bool GameProgress::QueueDeckRewards(int id, const CardDeck& deck) {
    assert(&deck == &g_BattleManager->players[id == 3 ? 0 : 1]->used_cards);
    assert(id == 3 || id == 8);
    reward_trace += id == 3 ? "D3" : "D8";
    return true;
}
bool GameProgress::QueueWeightedRewards(int id, const CardDeck& deck) {
    assert(&deck == &g_BattleManager->players[id == 3 ? 0 : 1]->used_cards);
    assert(id == 3 || id == 8);
    reward_trace += id == 3 ? "W3" : "W8";
    return true;
}

// The real queue releases and activates slots. Only asset construction is
// replaced with preallocated test fighters, recycled from the retired list.
void CharacterManager::Create(unsigned int slot, PlayerInfo* player) {
    assert(slot <= kOpponentReserve && !slots[slot]);
    assert(player->player_index == (slot == 0 ? 0 : 1));
    Character* fighter = available_fighters[slot];
    retired.remove(fighter);
    slots[slot] = fighter;
    fighter->opponent = 0;
    fighter->character_id = player->character;
    fighter->input_device = player->controller;
    fighter->control_mode = player->control_mode;
    if (player->control_mode == Character::kStoryOpponent) {
        fighter->deck.initial = player->deck;
        for (CardDeck::const_iterator it = player->deck.begin(); it != player->deck.end(); ++it) {
            CardDefinition& card = fighter->deck.definitions[*it];
            card.type = CardDefinition::kSpell;
            card.cost = static_cast<unsigned short>(*it * 100);
            card.story_duration = 600;
            card.image = 0;
        }
    }
    fighter->action = 0;
    fighter->max_hp = 10000;
    fighter->knocked_out = fighter->round_ready = fighter->hold_down = false;
    fighter->round_score = 0;
    memset(&fighter->input, 0, sizeof(fighter->input));
    fighter->ResetInputHistory();
    fighter->ResetInputBuffer();
    Trace(slot ? "right" : "left");
}

ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }
void SoundManager::Play(ResourceHandle) { assert(false); }

void BackgroundManager::Reset() { Trace("stage"); }
void CueStageTrack(const char* path) {
    if (GameMode() == kArcadeMode) {
        char expected[MAX_PATH];
        wsprintfA(expected, "data/bgm/st%02d.ogg", default_deck_id + 20);
        assert(strcmp(path, expected) == 0);
    } else {
        assert(strcmp(path, "data/bgm/st06.ogg") == 0);
    }
    Trace("cue");
}

void CScenarioData::Load(const char* path) {
    script_path = path;
    labels.clear();
}
void CScenarioData::AddCharacter(std::string key, std::string name, int slot, int x, int y,
                                 unsigned char red, unsigned char green, unsigned char blue) {
    assert(x == 160 && y == 0 && red == 160 && green == 160 && blue == 255);
    if (key == "win") {
        winner = name;
        winner_slot = slot;
    } else {
        assert(key == "lose");
        loser = name;
        loser_slot = slot;
    }
}
bool CScenarioData::SeekLabel(std::string name) {
    labels.push_back(name);
    return name == available + "0" || name == available + "1";
}

void Character::RemoveTopCard() {
    assert(!hand.empty());
    hand.pop_front();
    cards = static_cast<char>(hand.size());
}

#include "versus_input.h"

namespace {

void CheckOpening(CBattleManager& battle) {
    Expect("stage cue left right reset-left reset-right clear-effects "
           "hud-init rewards scenario-init");
    assert(g_Difficulty == 2 && g_StageId == 5 && capture.async_stage && !capture.fade_frames);
    assert(g_CharacterManager->roster.size() == 2);
    for (int i = 0; i < 2; ++i) {
        assert(g_CharacterManager->roster[i] == battle.players[i]);
        assert(battle.players[i]->opponent == battle.players[1 - i]);
    }
    assert(!battle.outcome && !battle.round_index && battle.phase == battle.kIntro);
    assert(!battle.phase_frame && !battle.fight_ready && !g_BattleFrame);
    assert(!g_WeatherTimer && g_WeatherId == Character::kNoWeather);
    assert(g_StageWeather == Character::kNoWeather && !g_StageWeatherFrame);
    assert(!g_PracticeSettings->recording_mode && !g_PracticeSettings->recording_frame);
    assert(!g_PracticeSettings->health && g_PracticeSettings->spirit_level == 5);
    for (int x = 0; x < kStageWidth; ++x)
        assert(!g_GroundHeight[x]);
    assert(random_rewards >= 2 && random_rewards <= 4);
    assert(battle.results.input == &controls);
}

void TestPhaseChanges(CBattleManager& battle, FrameHud& hud) {
    Character& left = *battle.players[0];
    Character& right = *battle.players[1];
    left.max_hp = 8800;
    right.max_hp = 9900;
    left.spirit = right.spirit = left.hp = right.hp = 0;
    battle.round_index = 0;
    battle.phase_frame = 90;
    battle.SetPhase(battle.kRoundStart);
    Expect("track");
    assert(!battle.phase_frame && left.hp == 8800 && right.hp == 9900);
    assert(left.spirit == Character::kFullSpirit && right.spirit == Character::kFullSpirit);
    assert(hud.effects.active.back()->action == 10);

    battle.round_index = 1;
    battle.SetPhase(battle.kRoundStart);
    Expect("");
    assert(hud.effects.active.back()->action == 11);
    left.round_ready = right.round_ready = true;
    battle.SetPhase(battle.kFight);
    assert(!left.round_ready && !right.round_ready);
    left.knocked_out = true;
    battle.SetPhase(battle.kRoundEnd);
    assert(!left.round_ready && right.round_ready && hud.effects.active.back()->action == 16);
    left.round_score = 1;
    right.round_score = 2;
    left.round_ready = true;
    right.round_ready = false;
    battle.SetPhase(battle.kMatchEnd);
    assert(left.round_ready && right.round_ready && hud.effects.active.back()->action == 17);
}

void TestVictory(CBattleManager& battle) {
    battle.players[0]->hold_down = true;
    const int modes[] = { kVersusPlayerMode, kVersusCpuMode, kHostMode, kClientMode };
    const char* expected[] = { "S3D3D8", "S3D3W8", "S3D3W8", "S3W3D8" };
    available = "common";
    for (int i = 0; i < 4; ++i) {
        reward_trace.clear();
        g_GameMode = modes[i];
        battle.SetPhase(battle.kResults);
        assert(reward_trace == expected[i]);
        assert(script_path == "data/scenario/south/win.txt");
        assert(winner == "south" && winner_slot == 1);
        assert(loser == "north" && loser_slot == 0);
        // The first missing number ends the contiguous range. The last
        // lookup is the selection, never the missing label.
        assert(labels.size() >= 4 && labels[labels.size() - 4] == "common0");
        assert(labels[labels.size() - 3] == "common1" && labels[labels.size() - 2] == "common2");
        assert(labels.back() == "common0" || labels.back() == "common1");
    }
    battle.players[0]->hold_down = false;
    battle.players[1]->hold_down = true;
    // Independent MT19937 seeds exercise all three character-specific
    // groups, including both entries of the last group.
    const unsigned seeds[] = { 7, 0, 1, 4 };
    const char* groups[] = { "southR", "southU", "south", "south" };
    const char* choices[] = { "southR0", "southU1", "south1", "south0" };
    g_GameMode = kVersusPlayerMode;
    for (int i = 0; i < 4; ++i) {
        SeedRandom(seeds[i]);
        reward_trace.clear();
        available = groups[i];
        battle.SetPhase(battle.kResults);
        assert(reward_trace == "S8D3D8" && script_path == "data/scenario/north/win.txt");
        assert(winner == "north" && winner_slot == 0 && loser == "south" && loser_slot == 1);
        assert(labels.size() == 4 && labels[0] == available + "0" && labels.back() == choices[i]);
    }

    battle.SetPhase(battle.kExit);
    assert(menu_type == 3 && paused_battle == &battle);
    paused_battle = 0;
}

void SetUpHudEffects(CInfoManagerBase& hud, PatternData& pattern) {
    pattern.frames.resize(1);
    hud.effects.textures.push_back(222);
    for (int id = 10; id <= 22; ++id)
        hud.effects.patterns[id] = &pattern;
    for (int id = 0; id <= Character::kNoWeather; ++id) {
        int action = 100 + 10 * id;
        g_WeatherEffects[id] = action;
        hud.effects.patterns[action] = &pattern;
        hud.effects.patterns[action + 2] = &pattern;
        hud.effects.patterns[action + 4] = &pattern;
    }
}

void TestBattleSetup(CharacterManager& actors, PracticeSettings& practice) {
    CBattleManagerBase* previous = g_BattleManager;
    CInfoManagerBase* previous_hud = g_InfoManager;
    CBattleManager battle;
    Fighter left(0), right(1);
    PatternData pattern;
    FrameHud hud;
    WeatherManager sky;
    g_BattleManager = &battle;
    g_WeatherManager = &sky;
    sky.weather = Character::kNoWeather;
    sky.current_sky = -1;
    sky.skies[5].assign(22, -1);
    SetUpHudEffects(hud, pattern);

    available_fighters[0] = &left;
    available_fighters[1] = &right;
    actors.slots[0] = actors.slots[1] = 0;
    actors.slots[2] = actors.slots[3] = 0;
    for (int i = 0; i < actors.kSlots; ++i)
        actors.active[i] = false;
    MatchSetup match;
    match.difficulty = 2;
    match.stage = 5;
    match.music = 6;
    match.seed = 123;
    BattleController devices[2];
    CInputManagerEx managers[2];
    for (int i = 0; i < 2; ++i) {
        managers[i].Clear();
        managers[i].playback = true;
        devices[i].manager = &managers[i];
        devices[i].control_option = 0;
        match.players[i].controller = &devices[i];
        match.players[i].character = i == 0 ? 3 : 8;
        match.players[i].player_index = i;
        match.players[i].palette = i + 1;
        match.players[i].control_mode = 0;
        match.players[i].deck.push_back(200 + i);
    }
    g_GameMode = kVersusPlayerMode;
    g_CharacterNames[3] = "north";
    g_CharacterNames[8] = "south";
    g_ReplayMode = 1;
    g_GroundHeight[0] = 10;
    g_GroundHeight[kStageWidth - 1] = 20;
    g_WeatherTimer = 900;
    g_StageWeatherFrame = 100;
    practice.recording_mode = PracticeSettings::kRecord;
    practice.recording_frame = 2;
    battle.Load(&match);
    CheckOpening(battle);
    TestRecordAndPlay(battle, hud, match);
    assert(left.decoded == 2 * kDuelInputs && right.decoded == 2 * kDuelInputs);
    TestPracticeRecording(battle, practice);
    TestPhaseChanges(battle, hud);
    TestVictory(battle);
    actors.roster.clear();
    available_fighters[0] = available_fighters[1] = 0;
    actors.slots[0] = actors.slots[1] = 0;
    actors.active[0] = actors.active[1] = false;
    g_BattleManager = previous;
    g_InfoManager = previous_hud;
    g_WeatherManager = 0;
}

} // namespace
