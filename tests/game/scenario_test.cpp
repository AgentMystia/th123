#define CINTERFACE
#include "game/scenario.h"
#include "battle/environment.h"
#include "core/character_name.h"
#include "game/scenario_commands.h"
#include "game/character_manager.h"
#include "io/text_resource.h"
#include "input/progress.h"
#include "../graphics/device_log.h"
#include "result_design.h"

#include <vector>

namespace {

int updates;
int font_changes;
int effect_resets;
int slot_releases;
PlayerInfo* guest_request;
int effect_layer;
int loaded;
int captions;
std::vector<unsigned int> released;

void CheckSetup(CScenarioData& scene) {
    const FontStyle& style = scene.style;
    assert(font_changes == 1 && style.height == 24 && style.outline);
    assert(style.margin_x == 0 && style.margin_y == 8);
    assert(style.spacing == 0 && style.line_spacing == 8);
    assert(style.red_top == 255 && style.blue_bottom == 0);
    assert(scene.script.factories.size() == 25 && scene.script.fallback);
    assert(loaded == 5 && scene.window.left_width == 16 && scene.window.right_width == 17);
    assert(scene.window.center_width == 19 && scene.window.loop_height == 32);
    assert(scene.window.textures[2] == 3 && !scene.window.sprites[2].texture);

    scene.Initialize(0);
    assert(!scene.input && scene.window_color == 0x80000000);
    assert(font_changes == 2 && style.red_bottom == 200 && style.green_bottom == 200);
    scene.SetTextColor(6, 128, 254);
    assert(font_changes == 3 && style.red_bottom == 6 && style.green_bottom == 128);
    assert(style.blue_bottom == 254 && style.red_top == 255);
    scene.Start();
    assert(updates == 3);
}

void CheckScript(CScenarioData& scene) {
    using namespace ScenarioCommands;
    scene.results.Adjust(-1, -2, -3);
    scene.Load("test");
    assert(effect_resets == 1 && slot_releases == 1);
    assert(!scene.results.visible && scene.results.ranks[0] == 2 && !scene.results.ranks[2]);
    assert(!scene.paused && !scene.signal && !scene.delay && !scene.pause_frames);
    assert(scene.text.empty() && scene.text_x == 8 && scene.text_y == 392 && scene.text_width == 624);

    CScript& script = scene.script;
    assert(script.commands.size() == 10);
    assert(script.Next()->id == kSleep);
    assert(scene.SeekLabel("first"));
    CComCharacter* character = static_cast<CComCharacter*>(script.Next());
    assert(character->id == kCharacter && character->name == "north");
    assert(character->x == -10 && character->y == 24 && character->side == -1);
    assert(character->red == 0xa1 && character->green == 0x2b && character->blue == 0xc0);
    Text* speech = static_cast<Text*>(script.Next());
    assert(speech->id == kText && speech->arg1 == "Unregistered:words");
    assert(script.Next()->id == kPlayBgm && script.Next()->id == kPlayBgm);
    WindowColor* color = static_cast<WindowColor*>(script.Next());
    assert(color->id == kWindowColor && color->arg1 == 9 && color->arg2 == 19);
    assert(color->arg3 == 127 && color->arg4 == 255);
    assert(!scene.SeekLabel("FIRST") && !script.Next());
    assert(scene.SeekLabel("first") && script.Next() == character);
    assert(scene.SeekLabel(std::string(20, 'a')) && script.Next()->id == kEnd);
    assert(!script.Next());
}

void CheckCast(CScenarioData& scene) {
    scene.AddCharacter("left", "north", -1, 12, -30, 64, 100, 90);
    const ScenarioPortrait& left = scene.portraits.find("left")->second;
    assert(left.name == "north" && left.x == 12 && left.y == 450);
    assert(left.side == -1 && left.direction == 1 && !left.texture);
    assert(!left.visible && !left.showing && !left.waiting_for_action && !guest_request);
    assert(left.red == 64 && left.green == 100 && left.blue == 90);

    // A duplicate key changes the font, but insert preserves the original portrait.
    scene.AddCharacter("left", "other", 2, 55, 11, 7, 8, 9);
    assert(scene.portraits.size() == 1 && left.name == "north" && !guest_request);
    assert(scene.style.red_bottom == 7 && scene.style.green_bottom == 8);

    g_CharacterNames[7] = "South";
    scene.AddCharacter("right", "south", 3, 55, -23, 8, 32, 128);
    const ScenarioPortrait& right = scene.portraits.find("right")->second;
    assert(right.x == 585 && right.y == 457 && right.direction == -1);
    assert(right.sprite.transform.scale.x == -1 && right.sprite.transform.scale.y == 1);
    assert(guest_request == &scene.guest && scene.guest.character == 7);
    assert(scene.guest.player_index == 3 && !scene.guest.controller && !scene.guest.palette);
    assert(!scene.guest.deck_slot && scene.style.blue_bottom == 128);
    scene.portraits.clear();
}

void CheckPortrait(ScenarioPortrait& portrait) {
    portrait.showing = true;
    portrait.speaking = false;
    portrait.slide = 30;
    portrait.inactive_offset = 0;
    for (int frame = 1; frame <= 30; ++frame) {
        portrait.Update();
        assert(portrait.visible && portrait.slide == 30 - frame);
        assert(portrait.inactive_offset == (frame < 10 ? 2 * frame : 20));
    }
    portrait.showing = false;
    portrait.speaking = true;
    for (int frame = 1; frame <= 30; ++frame) {
        portrait.Update();
        assert(portrait.visible == (frame < 30));
        assert(portrait.slide == frame);
        assert(portrait.inactive_offset == (frame < 10 ? 20 - 2 * frame : 0));
    }
}

void CheckBalloon(DialogueWindow& window) {
    window.lines.resize(1);
    DialogueLine& line = window.lines.front();
    line.texture = 10;
    line.sprite.SetTexture(10, 0, 0, 16, 16);
    line.opening_frames = 2;
    line.expansion_frames = 4;
    line.opacity = 0;
    line.width = 0;
    line.target_width = 120;
    const int widths[] = {30, 52, 74, 97, 120, 120};
    for (int i = 0; i < 6; ++i) {
        window.Update();
        assert(line.width == widths[i] && line.opacity == 0);
    }
    for (int frame = 1; frame <= 10; ++frame) {
        window.Update();
        assert(line.opacity == (frame < 9 ? 30 * frame : 255));
        assert((line.sprite.vertices[0].color >> 24) == line.opacity);
    }
    line.tail = 1;
    line.character_slot = -1;
    line.x = 100;
    line.y = 80;
    window.Draw();
    assert(g_Log.draw_count == 5);
    assert(g_Log.draws[0].texture == 1 && g_Log.draws[0].vertices[0].x == 99.5f);
    assert(g_Log.draws[1].texture == 3 && g_Log.draws[1].vertices[0].x == 115.5f);
    assert(g_Log.draws[2].texture == 2 && g_Log.draws[2].vertices[0].x == 235.5f);
    assert(g_Log.draws[3].texture == 4 && g_Log.draws[3].vertices[0].x == 176.0f);
    assert(g_Log.draws[4].texture == 10 && g_Log.draws[4].vertices[0].x == 131.5f);
    assert(g_Log.draws[4].vertices[0].y == 107.5f);

    // A short line drops the middle tile but uses the signed target width
    // to center the text. Integer division of -3 by two rounds toward zero.
    g_Log.draw_count = 0;
    line.tail = 2;
    line.target_width = -3;
    window.Update();
    assert(!line.width);
    window.Draw();
    assert(g_Log.draw_count == 4 && g_Log.draws[0].texture == 1);
    assert(g_Log.draws[1].texture == 2 && g_Log.draws[1].vertices[0].x == 115.5f);
    assert(g_Log.draws[2].texture == 5 && g_Log.draws[3].texture == 10);
    assert(g_Log.draws[3].vertices[0].x == 132.5f);
    g_Log.draw_count = 0;
    window.Reset();
    assert(window.lines.empty() && released.size() == 1 && released.back() == 10);
}

void AddLayer(CScenarioData::Images& images, int texture) {
    images.resize(1);
    images.front().texture = texture;
    images.front().sprite.SetTexture(texture, 0, 0, 8, 8);
}

void SetPortrait(ScenarioPortrait& p, int texture, bool speaking) {
    p.texture = texture;
    p.sprite.SetTexture(texture, 0, 0, 12, 16);
    p.x = 150;
    p.y = 200;
    p.slide = 0;
    p.visible = true;
    p.offset_y = 5;
    p.distance = 400;
    p.direction = 1;
    p.inactive_offset = speaking ? 0 : 20;
    p.speaking = speaking;
}

void CheckTextLayers(CScenarioData& scene) {
    // Long-lived lines cross-fade. The oldest layer is retired before a
    // third one can be created, even when a fade is still in progress.
    CScenarioData::Images& layers = scene.text_layers;
    assert(layers.empty() && scene.balloon_tail == 0 && scene.text_fade_step == 20);
    scene.SetText("first");
    assert(layers.size() == 1);
    ScenarioImage& first = layers.front();
    assert(first.texture == 20 && first.sprite.texture == 20);
    assert(first.sprite.width == 640 && first.sprite.height == 28);
    assert(first.sprite.transform.origin.x == -32 && first.sprite.transform.origin.y == 0);
    assert(first.opacity == 0 && first.fade_step == 20);
    for (int i = 1; i <= 13; ++i) {
        scene.AdvanceImages(layers);
        unsigned int opacity = i == 13 ? 255 : i * 20;
        assert(first.opacity == opacity && (first.sprite.vertices[0].color >> 24) == opacity);
    }
    assert(!first.fade_step);
    scene.FadeText();
    assert(first.fade_step == -20);
    scene.SetText("second");
    assert(layers.size() == 2);
    scene.AdvanceImages(layers);
    assert(layers.front().opacity == 235 && layers.back().opacity == 20);
    scene.SetText("third");
    assert(layers.size() == 2 && released.back() == 20);
    scene.auto_advance = true;
    scene.FadeText();
    assert(layers.size() == 1 && released.back() == 21);
    assert(layers.front().fade_step == -4 && !layers.front().opacity);
    scene.AdvanceImages(layers);
    assert(layers.empty() && released.back() == 22);
    scene.auto_advance = false;

    // An untextured fade darkens the scene with black. Reaching zero
    // leaves a transparent frame. The next negative step erases the layer.
    layers.push_back(ScenarioImage());
    layers.front().opacity = 8;
    layers.front().fade_step = -4;
    scene.AdvanceImages(layers);
    assert(layers.front().sprite.vertices[0].color == 0x04000000);
    scene.AdvanceImages(layers);
    assert(layers.size() == 1 && !layers.front().opacity);
    scene.AdvanceImages(layers);
    assert(layers.empty());
}

void CheckSpeakerChanges(CScenarioData& scene) {
    scene.SetText("caption");
    scene.show_window = true;
    scene.balloon_tail = 1;
    scene.speaker_slot = 0;
    scene.balloon_x = 32;
    scene.balloon_y = 100;
    scene.SetText("left");
    assert(!scene.show_window && scene.text_layers.empty() && released.back() == 23);
    DialogueWindow& window = scene.window;
    assert(window.lines.size() == 1);
    const DialogueLine& line = window.lines.front();
    assert(line.texture == 24 && line.x == 32 && line.y == 100);
    assert(line.tail == 1 && line.character_slot == 0);
    assert(line.sprite.width == 53 && line.sprite.height == 28);
    assert(line.width == 80 && line.target_width == 80);
    assert(line.opening_frames == 10 && !line.expansion_frames && !line.opacity);
    assert(!line.sprite.vertices[0].color);

    scene.SetText("longer");
    assert(window.lines.size() == 1 && released.back() == 24);
    const DialogueLine& second = window.lines.back();
    assert(second.width == 80 && second.target_width == 140);
    assert(!second.opening_frames && second.expansion_frames == 6);
    window.Update();
    assert(second.width == 92 && second.expansion_frames == 5);
    scene.speaker_slot = 1;
    scene.balloon_tail = 2;
    scene.SetText("right");
    assert(window.lines.size() == 1 && released.back() == 25);
    assert(window.lines.front().width == 110 && window.lines.front().opening_frames == 10);
    assert(window.lines.front().character_slot == 1 && window.lines.front().tail == 2);
    window.Reset();
    assert(released.back() == 26);
}

void CheckDraw(CScenarioData& scene) {
    AddLayer(scene.backgrounds, 11);
    AddLayer(scene.overlays, 12);
    AddLayer(scene.text_layers, 13);
    // Map order would draw the speaker first. The second pass must draw it last.
    ScenarioPortrait& speaker = scene.portraits["a"];
    ScenarioPortrait& other = scene.portraits["z"];
    CheckPortrait(speaker);
    SetPortrait(speaker, 14, true);
    SetPortrait(other, 15, false);
    scene.show_window = true;
    scene.window_height = 20;
    scene.Draw();
    assert(g_Log.draw_count == 6 && effect_layer == 4);
    assert(g_Log.draws[0].texture == 11 && g_Log.draws[1].texture == 12);
    assert(g_Log.draws[2].texture == 15 && g_Log.draws[3].texture == 14);
    assert(g_Log.draws[2].vertices[0].color == 0x80ffffff);
    assert(g_Log.draws[2].vertices[0].x == 129.5f && g_Log.draws[2].vertices[0].y == 224.5f);
    assert(g_Log.draws[3].vertices[0].color == 0xffffffff);
    assert(g_Log.draws[3].vertices[0].x == 149.5f && g_Log.draws[3].vertices[0].y == 204.5f);
    assert(g_Log.draws[4].vertices[0].color == 0x80000000 && g_Log.draws[5].texture == 13);
    assert(g_Log.draws[5].vertices[0].y == 393.5f);
    assert(scene.text_layers.front().sprite.transform.scale.y == 0.5f);

    g_Log.draw_count = 0;
    scene.window_color = 0;
    scene.Draw();
    assert(g_Log.draw_count == 5 && g_Log.draws[4].texture == 13);
    assert(g_Log.draws[4].vertices[0].y == 391.5f);
    assert(scene.text_layers.front().sprite.transform.scale.y == 1);
    assert(!panels);

    scene.ResetState();
    assert(scene.portraits.size() == 2 && !speaker.visible && !other.speaking);
    assert(speaker.slide == 30 && speaker.distance == 400 && !other.inactive_offset);
    assert(scene.backgrounds.empty() && scene.overlays.empty() && scene.text_layers.empty());
    assert(slot_releases == 2 && effect_resets == 2 && released.size() == 4);
    scene.Reset();
    assert(scene.portraits.empty() && slot_releases == 2 && effect_resets == 3);
    assert(released.size() == 6);
}

} // namespace

CharacterManager* g_CharacterManager;
CharacterManager::CharacterManager() {}
CharacterManager::~CharacterManager() {}
void CharacterManager::Load(unsigned int slot, PlayerInfo* player, bool async) {
    assert(this == g_CharacterManager && slot == 3 && async);
    assert(player && !guest_request);
    guest_request = player;
}

void CharacterManager::Release(unsigned int slot) {
    assert(this == g_CharacterManager && slot == 3);
    assert(effect_resets == slot_releases + 1);
    ++slot_releases;
}

template<>
CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx() { assert(entries.empty()); }

template<>
TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::~TObjectManagerBase() {
    assert(active.empty());
}

template<>
void TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::ReleaseAll() {
    assert(active.empty());
    ++effect_resets;
}

template<>
void TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::Visit(
    void (SystemEffectObjectBase::*render)()) {
    assert(active.empty() && render == &SystemEffectObjectBase::Render);
    effect_layer = g_Log.draw_count;
}

bool __fastcall TextResource::Load(const char* path) {
    assert(!strcmp(path, "test"));
    static const char sample[] =
        "# synthetic scenario\n"
        "Sleep:2\nLabel:first\nCharacter:north,-10,24,-1,A12bcZ\n"
        "Unregistered:words\nBgm:a\nPlayBgm:b\nWindowColor:9,19,127,255\n"
        "Label:first\nLabel:aaaaaaaaaaaaaaaaaaaa\nEnd:\n";
    size = sizeof(sample) - 1;
    text = new char[size + 1];
    memcpy(text, sample, size + 1);
    return true;
}

CFont::CFont() {}
CFont::~CFont() {}
void CFont::SetStyle(const FontStyle& new_style) {
    assert(new_style.face[0] && new_style.height == 24);
    ++font_changes;
}

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle handle) {
    static IDirect3DTexture9* texture = &g_TestTexture;
    assert(handle);
    return &texture;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    if (!strcmp(path, "data/infoeffect/result/rankFont.bmp")) {
        assert(!width && !height);
        return TextureHandle(33);
    }
    static const char* names[] = {
        "windowLeft.bmp", "windowRight.bmp", "windowLoop.bmp", "windowCenter.bmp",
        "windowCenterB.bmp"
    };
    assert(loaded < 5 && std::string(path) == std::string("data/scenario/effect/") + names[loaded]);
    *width = 16 + loaded;
    *height = 32;
    return TextureHandle(++loaded);
}

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned int width,
                                           unsigned int height, int* text_width, int* text_height) {
    static const char* lines[] = {"first", "second", "third", "caption", "left", "longer", "right"};
    static const int widths[] = {90, 80, 50, 49, 49, 109, 79};
    assert(captions < 7 && !strcmp(text, lines[captions]));
    assert(font && width == 1024 && height == 128);
    *text_width = widths[captions];
    *text_height = 24;
    return TextureHandle(20 + captions++);
}

void CTextureManager::GetSize(TextureHandle texture, unsigned int* width, unsigned int* height) {
    *width = texture == 33 ? 512 : 32;
    *height = texture == 33 ? 64 : 32;
}

bool CTextureManager::Release(TextureHandle texture) {
    if (!texture)
        return false;
    for (size_t i = 0; i < released.size(); ++i)
        assert(released[i] != texture);
    released.push_back(texture);
    return true;
}

// Simulate two empty interpreter steps then a negative stop status.
signed char CScenarioData::Update() { return ++updates == 3 ? -1 : 0; }
Camera g_Camera;
Character* CharacterManager::Get(unsigned int) const { assert(false); return 0; }
void CTile::Draw(float, float, int, int) { assert(false); }
void DrawMenuGears(unsigned char) { assert(false); }

GameProgress* GetGameProgress() { assert(false); return 0; }
bool GameProgress::QueueRandomReward() { assert(false); return false; }

int main() {
    AttachDevice();
    CharacterManager characters;
    g_CharacterManager = &characters;
    {
        CScenarioData scene;
        CheckSetup(scene);
        CheckScript(scene);
        CheckCast(scene);
        CheckBalloon(scene.window);
        CheckDraw(scene);
        CheckTextLayers(scene);
        CheckSpeakerChanges(scene);
    }
    assert(captions == 7 && released.size() == 19 && clears == 1);
    for (int i = 0; i < 5; ++i)
        assert(released[13 + i] == unsigned(i + 1));
    assert(released.back() == 33);
    return 0;
}
