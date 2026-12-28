#include "../battle/test_support.h"

#include "../battle/manager_stub.h"
#include "battle/match_setup.h"
#include "game/character_manager.h"
#include "game/network_display.h"
#include "game/scene_tasks.h"
#include "game/state.h"
#include "game/story_manager.h"
#include "input/direct_input.h"
#include "input/progress.h"
#include "../support/empty_scenario.h"
#include "../support/empty_design.h"

#include <string>

DirectInput g_DirectInput;
CBattleManagerBase* g_BattleManager;

namespace {

std::string events;
HANDLE load_complete;
HANDLE release_complete;
DWORD load_thread;
LONG deleted;
LONG disposed;

void Expect(const char* order) {
    assert(events == order);
    events.clear();
}

// Trace actual virtual dispatch. The digit is the slot the character came from.
void Record(char event, unsigned int slot) {
    events += event;
    events += static_cast<char>('0' + slot);
}

class Objects : public ICharacterObjectManager {
public:
    explicit Objects(unsigned int slot) : slot(slot) {}

    virtual void BeginFrame() { Record('B', slot); }
    virtual void Update() { Record('O', slot); }
    virtual void Draw(char layer) {
        assert(layer == -1);
        Record('D', slot);
    }
    virtual void DrawShadows() { Record('S', slot); }

    virtual CharacterObject* Create(CharacterObject*, Character*, short, float, float,
                                    char, char, const float*, int) { return 0; }
    virtual void ClearObjects() {}
    virtual void DrawCollision() {}
    virtual void ReplaceOpponent(Character*, Character*) {}
    virtual std::list<CharacterObject*>& Active() { return active; }

private:
    unsigned int slot;
    std::list<CharacterObject*> active;
};

class Actor : public Character {
public:
    Actor(unsigned int slot, int id) : slot(slot), children_set(slot) {
        character_id = id;
        objects = &children_set;
        action = kFirstSkill;
        time_stop = 0;
    }
    virtual ~Actor() {
        objects = 0;
        InterlockedIncrement(&deleted);
        if (GetCurrentThreadId() == g_CharacterManager->disposer.id) {
            InterlockedIncrement(&disposed);
            assert(SetEvent(release_complete));
        }
    }
    virtual void UpdateState() { Record('T', slot); }
    virtual void Update() { Record('U', slot); }
    virtual void HandleInput() { Record('I', slot); }
    virtual void Render() { Record('R', slot); }
    virtual void RenderShadow() { Record('H', slot); }

    virtual void InitializeAction() {}
    virtual bool HandleEvent(int) { return false; }
    virtual void DecodeCommands() {}
    virtual void CpuInput() {}
    virtual void NoCardInput() {}

private:
    unsigned int slot;
    Objects children_set;
};

class Battle : public ManagerStub<CBattleManagerBase> {
public:
    virtual void Load(MatchSetup*) { assert(false); }
    virtual void Reset() {
        assert(g_CharacterManager->roster.empty());
        events += 'M';
    }
};

} // namespace

void CRenderer::SetDepth(bool test, bool write) {
    assert(test == write);
    events += test ? '+' : '-';
}

void CRenderer::SetDepthFunc(D3DCMPFUNC func) {
    assert(func == D3DCMP_ALWAYS);
    events += 'A';
}

void BackgroundManager::Reset() {
    assert(!g_CharacterManager->roster.empty());
    events += 'B';
}

// The roster asks the story manager for a reserve actor. This test does
// not load a dialogue script or create its resources.
template CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx();

CScenarioData::CScenarioData() : paused(false), signal(0) {}
CScenarioData::~CScenarioData() {}
void CScenarioData::Initialize(CInputManagerCluster*) { assert(false); }
void CScenarioData::Reset() { assert(false); }
signed char CScenarioData::Update() { assert(false); return 0; }
void CScenarioData::Draw() { assert(false); }

StoryManager::StoryManager() {}
StoryManager::~StoryManager() {}

void StoryManager::PrepareOpponent(PlayerInfo* player) {
    assert(player == &g_MatchSetup.players[1]);
    player->character = 12;
}

// Stop at the per-character assets. The queue, events, COM workers, roster
// rebuilds and virtual calls are production code.
void CharacterManager::Create(unsigned int slot, PlayerInfo* player) {
    assert(!slots[slot]);
    slots[slot] = new Actor(slot, player->character);
    load_thread = GetCurrentThreadId();
    if (load_thread == loader.id) {
        assert(SetEvent(load_complete));
    }
}

static void TestOrder() {
    CharacterManager manager;
    assert(g_CharacterManager == &manager);
    assert(manager.loader.handle && manager.disposer.handle);
    for (int i = 0; i < CharacterManager::kSlots; ++i) {
        assert(!manager.Get(i) && !manager.IsActive(i) && !manager.Activate(i));
    }
    PlayerInfo* players = g_MatchSetup.players;
    manager.Load(4, players, false);
    manager.Release(~0u);
    assert(manager.roster.empty() && !load_thread);

    manager.Load(0, &players[0], false);
    manager.Load(1, &players[1], false);
    Character* left = manager.Get(0);
    Character* right = manager.Get(1);
    left->opponent = right;
    right->opponent = left;
    assert(manager.roster.empty());
    assert(manager.Activate(1) && manager.Activate(0) && manager.Activate(1));
    assert(manager.roster.size() == 2 && manager.roster[0] == left && manager.roster[1] == right);

    manager.Update();
    Expect("T0T1B0B1U0U1I0I1O0O1");
    manager.DrawObjects(-1);
    manager.DrawShadows();
    Expect("D0D1S0S1H0H1");

    left->action = Character::kFirstSkill - 1;
    manager.DrawCharacters();
    Expect("+AR0R1-");
    ++left->action;
    manager.DrawCharacters();
    Expect("+AR0R1-");
    --right->action;
    manager.DrawCharacters();
    Expect("+AR1R0-");
    --left->action;
    manager.DrawCharacters();
    Expect("+AR1R0-");

    StoryManager story;
    g_StoryManager = &story;
    LoadOpponent();
    assert(manager.Get(2)->character_id == 12 && !manager.IsActive(2));
    assert(load_thread == GetCurrentThreadId());
    g_StoryManager = 0;
    assert(manager.Activate(2));
    right->character_id = kNamazu;
    right->action = Character::kFirstSkill;
    manager.DrawCharacters();
    Expect("+AR1R0-R2");

    manager.Swap(0, 3);
    assert(!manager.Get(0) && !manager.IsActive(0));
    assert(manager.Get(3) == left && manager.IsActive(3));
    assert(manager.roster[0] == left);
    manager.Load(0, &players[0], false);
    assert(manager.Activate(0));
    assert(manager.roster.size() == 4 && manager.roster[3] == left);

    BackgroundManager background;
    Battle battle;
    g_BackgroundManager = &background;
    g_BattleManager = &battle;
    ResetBattle();
    Expect("BM");
    for (int i = 0; i < CharacterManager::kSlots; ++i) {
        assert(!manager.Get(i) && !manager.IsActive(i));
    }
    g_BackgroundManager = 0;
    g_BattleManager = 0;
}

static void TestProgress() {
    GameProgress progress;
    memset(progress.seen, 0, sizeof(progress.seen));
    progress.heard_tracks.insert(73);
    unsigned char before[sizeof(progress.heard_tracks)];
    memcpy(before, &progress.heard_tracks, sizeof(before));
    SetReplayMode(2);
    progress.MarkCharacterSeen(kMarisa);
    assert(!progress.seen[kMarisa]);

    SetReplayMode(0);
    CNetworkBase session;
    g_Network = &session;
    progress.MarkCharacterSeen(kReimu);
    assert(!progress.seen[kReimu]);
    g_Network = 0;
    progress.MarkCharacterSeen(kNamazu);
    progress.MarkCharacterSeen(kPlayableCharacters);
    // The two non-playable IDs would overwrite the adjacent track set.
    assert(!memcmp(before, &progress.heard_tracks, sizeof(before)));
    assert(progress.heard_tracks.count(73) == 1);
    progress.MarkCharacterSeen(kReimu);
    progress.MarkCharacterSeen(kSuwako);
    for (int i = 0; i < kPlayableCharacters; ++i) {
        assert(progress.seen[i] == (i == kReimu || i == kSuwako));
    }
}

static void TestWorkers() {
    CharacterManager manager;
    assert(manager.loader.id != manager.disposer.id);
    LoadOpponent();
    assert(manager.Get(2) && manager.Activate(2));
    manager.Load(2, &g_MatchSetup.players[0], true);
    assert(WaitForSingleObject(load_complete, 30000) == WAIT_OBJECT_0);
    assert(WaitForSingleObject(release_complete, 30000) == WAIT_OBJECT_0);
    assert(load_thread == manager.loader.id);
    assert(!manager.IsActive(2) && manager.roster.empty());
    assert(manager.Get(2)->character_id == g_MatchSetup.players[0].character);
}

int main() {
    load_complete = CreateEventA(0, FALSE, FALSE, 0);
    release_complete = CreateEventA(0, FALSE, FALSE, 0);
    assert(load_complete && release_complete);
    TestProgress();
    TestOrder();
    assert(deleted == 4);
    assert(ResetEvent(release_complete));
    TestWorkers();
    assert(deleted == 6 && disposed >= 1);
    assert(CloseHandle(load_complete) && CloseHandle(release_complete));
    return 0;
}
