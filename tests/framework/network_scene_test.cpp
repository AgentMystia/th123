#define CINTERFACE
#include "framework/scenes.h"
#include "../battle/manager_stub.h"
#include "../graphics/device_log.h"
#include "../support/session_fixture.h"
#include "battle/match_setup.h"
#include "battle/screen_fade.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/scene.h"
#include "game/scene_menus.h"
#include "game/state.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu.h"
#include "input/profile.h"
#include "io/game_config.h"
#include "replay/replay.h"
#include "sound/settings.h"

#pragma comment(lib, "imagehlp.lib")

signed char g_PlayerDevices[2] = { kNoDevice, kNoDevice };
CInputManager* g_PlayerInputs[2] = {};
CBattleManagerBase* g_BattleManager;
ScreenFade g_ScreenFade;

static int pending;
static int loads;
static int resets;
static int closes;
static int tracks;
static int volume;
static bool menu_visible;
static int watch_polls;
static bool append_input;
static int saved;

bool RequestScene(int next) {
    if (next == kResetBattle) {
        ++resets;
    } else {
        assert(next == kLoadBattle && !pending);
        pending = next;
        ++loads;
    }
    return true;
}

int PendingScene() { return pending; }
bool HasVisibleMenu() { return menu_visible; }
void CloseSceneMenus() { ++closes; }
void SetSoundVolume(int value) { volume = value; }
void PlayStageTrack(const char* path) {
    assert(!strcmp(path, "data/bgm/op2.ogg"));
    ++tracks;
}

// No transport is attached. A single synthetic word can complete the
// spectator's initial five-word buffer during one poll.
void CNetworkBase::PollWatch() {
    assert(this == CurrentNetwork());
    ++watch_polls;
    if (append_input) {
        assert(replay == CurrentReplay() && replay->InputCount() == 4);
        replay->PushInput(5);
        append_input = false;
    }
}

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck*, int) {
    assert(false);
    return NULL;
}

// Keep the filename deterministic. Save and load use the real replay format.
static const char kWatchFile[] = "replay/watch.rep";
int Replay::MakePath(char* path, const char* left, const char* right) {
    assert(this == CurrentReplay() && !strcmp(left, "one") && !strcmp(right, "two"));
    strcpy_s(path, MAX_PATH, kWatchFile);
    ++saved;
    return 0;
}

struct Session : SessionFixture {
    Session()
        : disconnected(false), setup_ready(false), peer_scene(kSceneBattle),
          scene(-1), polls(0), frames(0), reads(0), entries(0) {
        strcpy_s(identity.names[0], sizeof identity.names[0], "one");
        strcpy_s(identity.names[1], sizeof identity.names[1], "two");
        replay = CurrentReplay();
        replay_length = 0;
    }
    virtual void SetScene(int id) {
        assert(scene == -1);
        scene = id;
    }
    virtual bool EnterScene(int id) {
        assert(id == kSceneBattle && entries < 2);
        return ++entries == 2;
    }
    virtual bool Disconnected() { return disconnected; }
    virtual bool ReadSetup(MatchSetup* match) {
        assert(match == GetMatchSetup());
        ++reads;
        if (!setup_ready) {
            return false;
        }
        match->seed = 42;
        match->players[0].controller = &Profile(0)->controller;
        match->players[1].controller = &Profile(1)->controller;
        return true;
    }
    virtual void PollInputs() { ++polls; }
    virtual int PeerScene() { return peer_scene; }
    virtual bool AdvanceFrame() {
        if (!frames) {
            return false;
        }
        --frames;
        return true;
    }
    bool disconnected;
    bool setup_ready;
    int peer_scene, scene, polls, frames, reads, entries;
};

struct Battle : ManagerStub<CBattleManagerBase> {
    Battle() : result(0), ticks(0) { phase = kFight; }
    virtual void Load(MatchSetup*) { assert(false); }
    virtual int Update() {
        ++ticks;
        return result;
    }
    int result;
    int ticks;
};

#include "network_loading_checks.h"

template<class Scene>
static void TestBattle(int battle, int selection) {
    Session session;
    g_Network = &session;
    Battle manager;
    g_BattleManager = &manager;
    CInputManagerEx& input = Profile(0)->input;
    input.Clear();
    input.playback = true;
    input.input = kInputRight;
    g_Replay.ClearInputs();
    g_Replay.PushInput(12);
    int before = resets;
    {
        Scene scene;
        scene.Enter(kSceneLoading);
        assert(session.entries == 2 && scene.local_input == &input);
        session.disconnected = true;
        assert(scene.Update() == kSceneTitle && !session.polls && !manager.ticks);
        session.disconnected = false;
        session.frames = 3;
        assert(scene.Update() == battle && manager.ticks == 3);
        assert(input.held.horizontal == 1 && session.polls == 1);
        assert(session.recorded_inputs.size() == 1 && session.recorded_inputs[0] == 12);
        g_Replay.PushInput(34);
        assert(scene.Update() == battle && manager.ticks == 3);
        assert(session.recorded_inputs.size() == 2 && session.recorded_inputs[1] == 34);

        session.peer_scene = kSceneSelect;
        session.frames = 2;
        assert(scene.Update() == selection && session.replay_length == 2);
        assert(session.frames == 2 && manager.ticks == 3);
        session.recorded_inputs.push_back(56);
        session.peer_scene = kSceneBattle;
        manager.result = 1;
        assert(scene.Update() == selection && session.replay_length == 2);
        assert(session.frames == 1 && manager.ticks == 4);

        // Menus and the results phase take a single step without polling.
        session.replay_length = 0;
        menu_visible = true;
        manager.result = 0;
        assert(scene.Update() == battle && session.replay_length == 3);
        assert(manager.ticks == 5 && session.frames == 1 && session.polls == 4);
        menu_visible = false;
        manager.phase = Battle::kResults;
        manager.result = 1;
        MenuInput()->held.buttons[1] = 3;
        assert(scene.Update() == kSceneSelectSV && manager.ticks == 6);
        assert(MenuCounters()->buttons[1] == (selection == kSceneSelectCL ? 0 : 3));
        MenuInput()->Clear();
        scene.Leave(selection);
    }
    assert(resets == before + 1);
    g_BattleManager = NULL;
    g_Network = NULL;
}

static void TestWatchBattle() {
    Session session;
    g_Network = &session;
    Battle manager;
    g_BattleManager = &manager;
    g_Replay.ClearInputs();
    for (int i = 1; i <= 4; ++i) {
        g_Replay.PushInput(static_cast<unsigned short>(i));
    }
    CBattleWatch scene;
    int polls = watch_polls;
    append_input = true;
    scene.Enter(kSceneLoadingWatch);
    assert(!append_input && watch_polls == polls + 1 && g_Replay.InputCount() == 5);
    scene.Enter(kSceneLoadingWatch);
    assert(watch_polls == polls + 1);
    session.disconnected = true;
    assert(scene.Update() == kSceneTitle && watch_polls == polls + 1);
    session.disconnected = false;
    MenuInput()->held.buttons[1] = 1;
    assert(scene.Update() == kSceneTitle);
    MenuInput()->held.buttons[1] = 2;
    session.frames = 2;
    assert(scene.Update() == kSceneBattleWatch && manager.ticks == 2);
    assert(watch_polls == polls + 2);
    MenuInput()->Clear();

    // Direct scene transitions do not trigger the spectator save path.
    GetGameConfig()->replay_save_mode = 0;
    for (manager.result = 1; manager.result <= 2; ++manager.result) {
        session.frames = 2;
        assert(scene.Update() == kSceneLoadingWatch && session.frames == 1 && !saved);
    }
    session.recorded_inputs.push_back(0x1234);
    session.recorded_inputs.push_back(0xabcd);
    manager.result = 0;
    manager.phase = Battle::kResults;
    GetGameConfig()->replay_save_mode = 1;
    assert(scene.Update() == kSceneLoadingWatch && !saved && g_Replay.InputCount() == 5);
    GetGameConfig()->replay_save_mode = 2;
    session.frames = 1;
    assert(scene.Update() == kSceneLoadingWatch && saved == 1 && !g_Replay.InputCount());
    Replay file;
    assert(file.Load(kWatchFile) && file.rounds.size() == 1);
    assert(file.header.mode == kSpectatorMode && file.rounds[0].seed == 42);
    assert(file.rounds[0].inputs == session.recorded_inputs);

    GetGameConfig()->replay_save_mode = 0;
    session.peer_scene = kSceneSelect;
    session.frames = 2;
    assert(scene.Update() == kSceneLoadingWatch && saved == 2 && session.frames == 2);
    assert(!g_Replay.InputCount() && session.recorded_inputs.size() == 2);
    GetGameConfig()->sound_volume = 47;
    scene.Leave(kSceneLoadingWatch);
    assert(volume == 47 && closes == 2);
    g_BattleManager = NULL;
    g_Network = NULL;
}

int main() {
    AttachDevice();
    TestLoading<CLoadingSV>(kSceneLoadingSV, kSceneBattleSV);
    TestLoading<CLoadingCL>(kSceneLoadingCL, kSceneBattleCL);
    TestWatchLoading();
    TestBattle<CBattleSV>(kSceneBattleSV, kSceneSelectSV);
    TestBattle<CBattleCL>(kSceneBattleCL, kSceneSelectCL);
    TestWatchBattle();
    assert(resets == 3 && loads == 3 && !pending);
    return 0;
}
