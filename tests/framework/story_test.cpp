#define CINTERFACE
#include "framework/scenes.h"
#include "../graphics/device_log.h"
#include "battle/match_setup.h"
#include "core/character_name.h"
#include "game/scene_menus.h"
#include "game/story_manager.h"
#include "input/controls.h"
#include "input/menu.h"
#include "input/progress.h"
#include "io/text_resource.h"
#include "sound/track.h"
#include "../support/empty_scenario.h"
#include "../support/empty_design.h"

CFont::CFont() {}
CFont::~CFont() {}

template<>
CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx() { assert(entries.empty()); }

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle) {
    assert(false);
    return 0;
}

void CTextureManager::GetSize(TextureHandle, unsigned int*, unsigned int*) { assert(false); }
bool CTextureManager::Release(TextureHandle) { assert(false); return false; }

StoryManager* g_StoryManager;
int g_RequestedMenu = kNoMenu;

static bool menu_open;
static bool key_pressed;
static int key_polls;
static int closed;
static int fades;
static int completed;
static int reset;
static int cleared;
static int scenario_updates;
static int credits_updates;
static int starts;
static signed char status;
static bool credits_active;
static std::string drawing;
static std::string path_loaded;

bool HasVisibleMenu() { return menu_open; }
void CloseSceneMenus() { ++closed; }
bool KeyPressed(unsigned char key, bool shift, bool alt, bool control) {
    assert(key == 1 && !shift && !alt && !control);
    ++key_polls;
    return key_pressed;
}

void FadeOutStageTrack(int duration, int delay) {
    assert(duration == 1000 && delay == 0);
    ++fades;
}

GameProgress* GetGameProgress() {
    static GameProgress progress;
    return &progress;
}

void GameProgress::CompleteStory(int character, int difficulty) {
    assert(character == 3 && difficulty == g_StoryManager->difficulty);
    ++completed;
}

// Keep the real CSV parser and cursors. Each row after an opponent has one
// card per difficulty, then a phase value independent of the difficulty.
bool __fastcall TextResource::Open(const char* path) {
    assert(!strcmp(path, "data/csv/north/story.csv"));
    static const char source[] =
        "2\n"
        "1,east,2\n"
        "10,11,12,13,4\n"
        "20,21,22,23,15\n"
        "2,north,1\n"
        "30,31,32,33,8\n";
    size = sizeof(source) - 1;
    text = new char[size + 1];
    memcpy(text, source, size + 1);
    return true;
}

CScenarioData::CScenarioData() : paused(false), signal(0) {}
CScenarioData::~CScenarioData() {}
void CScenarioData::Initialize(CInputManagerCluster* input) { assert(!input); }
void CScenarioData::Reset() { ++reset; }
signed char CScenarioData::Update() {
    ++scenario_updates;
    return status;
}
void CScenarioData::Draw() { drawing += "scenario "; }
void CScenarioData::Load(const char* path) { path_loaded = path; }
void CScenarioData::Start() { ++starts; }
bool CScenarioData::SeekLabel(std::string name) { return name == "next"; }

OpeningLayer::~OpeningLayer() { assert(textures.empty()); }
OpeningScript::OpeningScript() { notification = 0; }
OpeningScript::~OpeningScript() {}
void OpeningScript::Initialize() {}
bool OpeningScript::Load(const char* path) {
    assert(!strcmp(path, "data/scene/staffroll/staffroll_north.txt"));
    return true;
}
void OpeningScript::Clear() { ++cleared; }
bool OpeningScript::Update() {
    ++credits_updates;
    return credits_active;
}
void OpeningScript::Draw() { drawing += "credits"; }

static void CheckOpponents(int difficulty) {
    StoryManager story;
    story.Initialize(3, 0, difficulty);
    assert(story.name == "north" && story.count == 2 && story.sequence == 0);
    assert(story.difficulty == difficulty);
    PlayerInfo next;
    next.deck.push_back(0);
    story.PrepareOpponent(&next);
    assert(next.character == 5 && next.deck.size() == 2);
    assert(next.deck[0] == 10 + difficulty && next.deck[1] == 20 + difficulty);
    assert(story.pending == story.phases && story.phases.size() == 2);
    assert(story.NextPhase() == 4 && story.phases.front() == 4);
    assert(story.pending.front() == 15);

    // The next opponent replaces even the parts of the previous phase list
    // that were never consumed.
    story.PrepareOpponent(&next);
    assert(next.character == 3 && next.deck.size() == 1 && next.deck[0] == 30 + difficulty);
    assert(story.phases.size() == 1 && story.NextPhase() == 8 && story.pending.empty());

    const int before = starts;
    story.LoadScenario();
    assert(path_loaded == "data/scenario/north/000.txt" && story.sequence == 1);
    story.LoadScenario();
    assert(path_loaded == "data/scenario/north/001.txt" && story.sequence == 2);
    assert(starts == before + 2);
    assert(story.SeekLabel("next") && !story.SeekLabel("missing"));
}

static void CheckEnding(StoryManager& story) {
    Ending scene;
    assert(scene.playing && !scene.rolling && !scene.fading && !scene.opacity);
    const int before = starts;
    scene.Enter(kSceneBattle);
    assert(completed == 1 && starts == before + 1);
    assert(path_loaded == "data/scenario/north/ed.txt");

    menu_open = true;
    assert(scene.Update() == kSceneEnding);
    g_RequestedMenu = 1;
    assert(scene.Update() == kSceneTitle);
    g_RequestedMenu = kNoMenu;
    menu_open = false;
    assert(!scenario_updates && !credits_updates && !key_polls);

    // Any nonzero signed update result, including -1, keeps the scene playing.
    status = -1;
    assert(scene.Update() == kSceneEnding && scene.playing && !scene.rolling);
    status = 1;
    story.scenario.signal = 1;
    story.scenario.paused = true;
    credits_active = true;
    assert(scene.Update() == kSceneEnding && scene.rolling && story.scenario.paused);
    story.scenario.signal = 0;
    scene.credits.notification = 1;
    assert(scene.Update() == kSceneEnding && !story.scenario.paused && !key_polls);

    status = 0;
    assert(scene.Update() == kSceneEnding && !scene.playing && key_polls == 1);
    key_pressed = true;
    assert(scene.Update() == kSceneTitle && fades == 1);
    key_pressed = false;
    assert(scenario_updates == 4 && credits_updates == 4);
    scene.Leave(kSceneTitle);
    assert(closed == 1);
}

static void CheckCreditsEnd(StoryManager& story) {
    Ending scene;
    story.scenario.signal = 1;
    status = 1;
    credits_active = false;
    assert(scene.Update() == kSceneTitle && !scene.rolling && fades == 1);
    story.scenario.signal = 0;
    status = 0;
    key_pressed = true;
    assert(scene.Update() == kSceneTitle && fades == 1);
    key_pressed = false;
}

static void CheckDrawing() {
    Ending scene;
    g_Log.begin_result = E_FAIL;
    assert(!scene.Draw() && !g_Log.ends && drawing.empty());
    g_Log.begin_result = D3D_OK;
    assert(scene.Draw() && drawing == "scenario credits" && !g_Log.draw_count);
    scene.fading = true;
    menu_open = true;
    for (int i = 1; i <= 17; ++i) {
        drawing.clear();
        assert(scene.Update() == kSceneEnding && scene.opacity == i * 15);
        assert(scene.Draw() && g_Log.draw_count == i);
        assert(drawing == (i == 17 ? "" : "scenario credits"));
        const DrawCall& draw = g_Log.draws[i - 1];
        assert(draw.type == D3DPT_TRIANGLESTRIP && draw.count == 2);
        assert(draw.vertices[0].color == D3DCOLOR_ARGB(i * 15, 0, 0, 0));
        assert(draw.vertices[3].x == 639.5f && draw.vertices[3].y == 479.5f);
    }
    assert(scene.Update() == kSceneEnding && scene.opacity == 255);
    assert(g_Log.begins == 19 && g_Log.ends == 18);
}

int main() {
    AttachDevice();
    g_CharacterNames[3] = "north";
    g_CharacterNames[5] = "east";
    for (int i = 0; i < 4; ++i) {
        CheckOpponents(i);
    }
    assert(reset == 4);
    StoryManager story;
    g_StoryManager = &story;
    GetMatchSetup()->players[0].character = 3;
    story.Initialize(3, 0, 1);
    CheckEnding(story);
    CheckCreditsEnd(story);
    CheckDrawing();
    assert(cleared == 3);
    return 0;
}
