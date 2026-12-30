#include "scenario_fixture.h"
#include "battle/character.h"
#include "core/sound.h"
#include "game/mode.h"
#include "input/controls.h"
#include "replay/replay.h"
#include "sound/track.h"
#include "../support/direct_input_stub.h"

#include <mbctype.h>

namespace {

int objects_created;
int stages_changed;
int actor_attempts;
int slot_releases;
int staff_rolls;
unsigned next_texture = 100;
std::vector<std::string> captions;
PlayerInfo* guest_request;

void CheckTimeline(CScenarioData& scene, CInputManager& input, ReplayRound& round) {
    SetReplayMode(1);
    scene.Load(
        "WindowColor:64,11,22,33\n"
        "WindowPos:14,25\nFont:Arial,24,7,11\nStage:4,12\n"
        "Background:bg.bmp\nCG:BLACK,0,0,85\n"
        "Object:smoke,12,5,7\nLabel:Start\n"
        "Sleep:2\nCounter@\nEnd:\n");
    scene.Start();
    assert(scene.text_x == 14 && scene.text_y == 25 && scene.window_color == 0x400b1621);
    assert(!strcmp(scene.style.face, "Arial") && scene.style.margin_y == 7);
    assert(!scene.style.spacing && scene.style.line_spacing == 11);
    assert(objects_created == 1 && stages_changed == 1);
    assert(scene.backgrounds.size() == 1 && scene.backgrounds.back().texture);
    assert(scene.overlays.size() == 1 && !scene.overlays.back().texture);
    assert(scene.overlays.back().fade_step == 3 && scene.text_fade_step == 3);

    // The sleep command and each subsequent countdown step return to the game.
    assert(scene.Update() == 1 && scene.delay == 2);
    assert(scene.backgrounds.back().opacity == 5 && scene.overlays.back().opacity == 3);
    assert(scene.Update() == 1 && scene.delay == 1);
    assert(scene.Update() == 1 && scene.delay == 0 && !scene.paused);
    assert(scene.Update() == 1 && scene.paused && scene.show_window);
    assert(scene.text == "Counter<br>" && scene.text_layers.size() == 1);
    assert(captions.size() == 1 && captions.back() == "Counter");
    input.held.buttons[0] = 2;
    assert(scene.Update() == 1 && scene.paused && scene.window_height == 4);
    assert(round.inputs.empty());
    input.held.buttons[0] = 1;
    g_BattleFrame = 0x1000b;
    assert(scene.Update() == -1 && scene.ending && !scene.show_window);
    assert(round.inputs.size() == 1 && round.inputs.front() == 11);
    assert(scene.Update() == 0 && !scene.ending && scene.backgrounds.empty());
    input.Clear();
}

void CheckPages(CScenarioData& scene, CInputManager& input, ReplayRound& round) {
    SetReplayMode(2);
    scene.Load("Color:blue\nFirst@\nSecond\\\nThird@\nColor:End\nEnd:\n");
    assert(scene.Update() == 1 && scene.paused && !scene.new_page);
    assert(captions.back() == "<color blue>First");
    input.held.buttons[0] = 1;
    g_BattleFrame = 10;
    assert(scene.Update() == 1 && scene.paused && !scene.new_page);
    assert(round.inputs.size() == 1);
    ++g_BattleFrame;
    assert(scene.Update() == 1 && scene.paused && scene.new_page);
    assert(round.inputs.empty() && captions.back() == "<color blue>First<br>Second");
    round.inputs.push_back(12);
    ++g_BattleFrame;
    assert(scene.Update() == 1 && !scene.new_page && scene.paused);
    assert(captions.back() == "<color blue>Third" && scene.text_layers.size() == 2);
    assert(scene.text_layers.front().fade_step == -20);
    round.inputs.push_back(13);
    ++g_BattleFrame;
    assert(scene.Update() == -1 && round.inputs.empty());
    assert(scene.text_color.empty() && scene.text == "<color blue>Third<br></color>");
    assert(scene.Update() == 0);
    input.Clear();
}

void CheckSpeech(CScenarioData& scene, CInputManager& input) {
    SetReplayMode(0);
    // CP932 includes valid two-byte glyphs with either marker as the trail byte.
    // The interior marker in the first line is also ordinary text.
    scene.Load("a@b\nx\x81\x40\ny\x81\x5c\nLast@\nEnd:\n");
    assert(scene.Update() == 1 && scene.paused && !scene.new_page);
    assert(captions.back() == "a@b<br>x\x81\x40<br>y\x81\x5c<br>Last");
    for (int frame = 1; frame <= 10; ++frame) {
        assert(scene.Update() == 1 && scene.window_height == frame * 4);
        assert(!scene.text_layers.back().opacity);
    }
    assert(scene.Update() == 1 && scene.text_layers.back().opacity == 20);
    input.held.buttons[2] = 4;
    assert(scene.Update() == -1 && scene.Update() == 0);
    input.Clear();

    scene.Load("Character:fixed,50,12,-1,ABCDEF\nBalloon:fixed,2,32,50\n"
               "One@\nTwo@\nBalloon:missing,1,0,0\nThree@\nEnd:\n");
    assert(scene.Update() == 1 && scene.window.lines.size() == 1);
    const DialogueLine& line = scene.window.lines.front();
    assert(!scene.show_window && scene.text_layers.empty());
    assert(line.x == 32 && line.y == 50 && line.character_slot == -1);
    assert(line.tail == 2 && line.opening_frames == 10 && !line.expansion_frames);
    assert(scene.portraits.find("fixed")->second.speaking);
    input.held.buttons[2] = 1;
    assert(scene.Update() == 1 && scene.window.lines.size() == 1);
    assert(!scene.window.lines.front().opening_frames);
    assert(scene.window.lines.front().expansion_frames == 6);
    assert(scene.Update() == 1 && scene.window.lines.empty() && !scene.balloon_tail);
    assert(scene.show_window && scene.text_layers.size() == 1);
    assert(captions.back() == "One<br>Two<br>Three");
    assert(scene.Update() == -1 && scene.Update() == 0);
    input.Clear();
}

void CheckAutomatic(CScenarioData& scene) {
    SetReplayMode(0);
    scene.Load("Next:2\nPage\\\nStaffRoll:\nEnd:\n");
    assert(scene.Update() == 1 && scene.paused && scene.pause_frames == 2);
    assert(scene.Update() == 1 && scene.paused && scene.pause_frames == 1);
    assert(scene.Update() == 1 && !scene.paused && scene.signal == 1);
    assert(staff_rolls == 1 && scene.auto_advance);
    assert(scene.Update() == -1 && scene.ending && !scene.signal);
    assert(scene.Update() == 0);
}

void CheckImageCommands(CScenarioData& scene) {
    scene.Load("Character:host,40,0,0,884422\nFace:missing,skip\n"
               "WindowColor:0,255,128,64\nCG:bg.bmp,7,-11,510\n"
               "Hide:0\nSleep:0\nHide:1\nSleep:0\nEnd:\n");
    assert(scene.Update() == 1 && !scene.window_color && scene.speaker.empty());
    assert(scene.overlays.size() == 1 && scene.overlays.back().texture);
    const ScenarioImage& image = scene.overlays.back();
    assert(image.fade_step == 1 && !image.opacity);
    assert(image.sprite.transform.origin.x == -7 && image.sprite.transform.origin.y == 11);
    ScenarioPortrait& host = scene.portraits.find("host")->second;
    assert(host.showing && !host.visible);
    assert(scene.Update() == 1 && !host.showing && host.visible);
    assert(image.opacity == 1 && !scene.show_window);
    assert(scene.Update() == -1 && !host.visible && scene.ending);
    assert(scene.Update() == 0 && scene.overlays.empty());

    // A non-Start label and an unknown actor action both fall through.
    scene.Load("Label:continue\nAction:absent,4\n");
    assert(scene.Update() == 0 && !scene.ending);
}

void CheckGuest(CScenarioData& scene) {
    g_CharacterNames[0] = "guest";
    scene.Load("Character:guest,18,-15,3,AABBCC\nFace:guest,neutral\nAction:guest,42\nEnd:\n");
    assert(scene.Update() == 1 && scene.paused && guest_request == &scene.guest);
    assert(scene.speaker == "guest" && scene.speaker_slot == 3);
    assert(scene.style.red_bottom == 0xaa && scene.style.blue_bottom == 0xcc);
    ScenarioPortrait& actor = scene.portraits.find("guest")->second;
    assert(actor.texture && actor.showing && actor.action == 42 && actor.waiting_for_action);
    assert(actor.sprite.transform.origin.x == 64 && actor.sprite.transform.origin.y == 91);
    assert(actor.sprite.transform.scale.x == -1 && !actor_attempts);
    // A guest still loading holds the action at the cursor for another frame.
    assert(scene.Update() == 1 && scene.paused && actor_attempts == 1);
    assert(actor.visible && actor.slide == 29);
    SetReplayMode(2);
    assert(scene.Update() == 1 && scene.paused && actor_attempts == 1);
    assert(actor.slide == 28);
    SetReplayMode(0);
}

void CheckResults(CScenarioData& scene, CInputManager& input, ReplayRound& round) {
    scene.Load("Result:\nEnd:\n");
    assert(scene.Update() == 1 && scene.results.visible);
    scene.results.phase = ScenarioResults::kWait;
    for (int i = 0; i < ScenarioResults::kRows; ++i)
        scene.results.ranks[i] = 0;
    // Dismissing the panel records a single word, even for a held skip button.
    SetReplayMode(1);
    g_BattleFrame = 0x10038;
    input.held.buttons[2] = 9;
    assert(scene.Update() == 1 && scene.results.phase == ScenarioResults::kFadeOut);
    assert(round.inputs.size() == 1 && round.inputs.front() == 56);
    input.Clear();
    scene.results.frame = 60;
    assert(scene.Update() == 1 && !scene.results.visible);
    assert(scene.Update() == -1 && scene.Update() == 0);

    scene.Load("Result:\nEnd:\n");
    assert(scene.Update() == 1 && scene.results.visible);
    scene.results.phase = ScenarioResults::kWait;
    for (int i = 0; i < ScenarioResults::kRows; ++i)
        scene.results.ranks[i] = 0;
    // The next marker is deliberately equal. A single update may only
    // consume one, even after another wrap of the battle clock.
    round.inputs.push_back(56);
    g_BattleFrame = 0x20037;
    input.held.buttons[2] = 9;
    SetReplayMode(2);
    assert(scene.Update() == 1 && scene.results.phase == ScenarioResults::kWait);
    assert(round.inputs.size() == 2 && round.inputs.front() == 56);
    ++g_BattleFrame;
    assert(scene.Update() == 1 && scene.results.phase == ScenarioResults::kFadeOut);
    assert(round.inputs.size() == 1 && round.inputs.front() == 56);
    ++g_BattleFrame;
    input.Clear();
    scene.results.frame = 60;
    assert(scene.Update() == 1 && !scene.results.visible);
    assert(scene.Update() == -1 && scene.Update() == 0);
    assert(round.inputs.size() == 1 && round.inputs.front() == 56);
    round.inputs.clear();

    // An empty queue still supplies a zero marker at a wrap boundary.
    scene.Load("Result:\nEnd:\n");
    assert(scene.Update() == 1 && scene.results.visible);
    scene.results.phase = ScenarioResults::kWait;
    for (int i = 0; i < ScenarioResults::kRows; ++i)
        scene.results.ranks[i] = 0;
    g_BattleFrame = 0x2ffff;
    assert(scene.Update() == 1 && scene.results.phase == ScenarioResults::kWait);
    ++g_BattleFrame;
    assert(scene.Update() == 1 && scene.results.phase == ScenarioResults::kFadeOut);
    assert(round.inputs.empty());
    scene.results.frame = 60;
    assert(scene.Update() == 1 && !scene.results.visible);
    assert(scene.Update() == -1 && scene.Update() == 0);
}

} // namespace

unsigned int g_BattleFrame;
Replay* CurrentReplay() { return &g_Replay; }
bool KeyPressed(unsigned char, bool, bool, bool) { assert(false); return false; }
void SetKeyHeld(unsigned char, unsigned char) { assert(false); }

bool __fastcall TextResource::Load(const char* script) {
    size = strlen(script);
    text = new char[size + 1];
    memcpy(text, script, size + 1);
    return true;
}

TextureHandle CTextureManager::Load(const char* path, unsigned* width, unsigned* height) {
    if (!strcmp(path, "bg.bmp") || !strcmp(path, "data/character/guest/stand/neutral.bmp")) {
        *width = 129;
        *height = 91;
        return next_texture++;
    }
    return LoadWindowTexture(path, width, height);
}

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned width,
                                           unsigned height, int* text_width, int* text_height) {
    assert(font && width == 1024 && height == 128);
    captions.push_back(text);
    *text_width = 64;
    *text_height = 24;
    return next_texture++;
}

void CharacterManager::Load(unsigned slot, PlayerInfo* player, bool async) {
    assert(slot == 3 && player && player->character == 0 && async);
    guest_request = player;
}

void CharacterManager::Release(unsigned slot) {
    assert(slot == 3);
    ++slot_releases;
}

bool CharacterManager::IsActive(unsigned slot) const {
    assert(slot == 3);
    return false;
}

bool CharacterManager::Activate(unsigned slot) {
    assert(slot == 3);
    ++actor_attempts;
    return false;
}

Character* CharacterManager::Get(unsigned) const { assert(false); return 0; }
void Character::ReplaceOpponent(Character*) { assert(false); }
void AttackObject::PlayCharacterSound(unsigned) { assert(false); }

template<>
void TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::ForEach(
    void (SystemEffectObjectBase::*update)()) {
    assert(active.empty() && update == &SystemEffectObjectBase::Update);
}

template<>
SystemEffectObjectBase* SystemEffects::Create(const char* path, short id, float x, float y) {
    assert(!strcmp(path, "smoke") && id == 12 && x == 5 && y == 7);
    ++objects_created;
    return 0;
}

void Environment::ChangeStage(int stage, int fade_frames) {
    assert(stage == 4 && fade_frames == 12);
    ++stages_changed;
}

void PlayStageTrack(const char*) { assert(false); }
void CrossfadeStageTrack(const char*, int, bool) { assert(false); }
void FadeStageTrack(int, int) { assert(false); }
void StopStageTrack() { assert(false); }
void PlaySystemSound(unsigned) { assert(false); }
void FadeOutStageTrack(int duration, int delay) {
    assert(duration == 5000 && delay == 1000);
    ++staff_rolls;
}

int main() {
    assert(_setmbcp(932) == 0);
    AttachDevice();
    CharacterManager characters;
    g_CharacterManager = &characters;
    ReplayRound round;
    g_Replay.current = &round;
    CInputManager input;
    {
        CScenarioData scene;
        scene.Initialize(&input);
        CheckTimeline(scene, input, round);
        CheckPages(scene, input, round);
        CheckSpeech(scene, input);
        CheckAutomatic(scene);
        CheckImageCommands(scene);
        CheckGuest(scene);
        CheckResults(scene, input, round);
    }
    g_Replay.current = 0;
    assert(clears == 1 && released.size() == next_texture - 100 + 6);
    return 0;
}
