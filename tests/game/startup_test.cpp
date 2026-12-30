#include "game/startup.h"
#include "battle/cards.h"
#include "battle/weather.h"
#include "core/character_id.h"
#include "core/character_name.h"
#include "core/resource_key.h"
#include "effects/sprite_effects.h"
#include "framework/fatal_error.h"
#include "game/character_stage.h"
#include "game/common.h"
#include "game/scene.h"
#include "game/state.h"
#include "graphics/renderer.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu.h"
#include "input/profile.h"
#include "input/progress.h"
#include "io/game_config.h"
#include "io/profiles.h"
#include "io/system.h"
#include "sound/manager.h"
#include "sound/settings.h"
#include "sound/stream.h"
#include "sound/track_state.h"
#include "../graphics/test_device.h"
#include "../support/session_fixture.h"

#include <assert.h>
#include <cstring>

// Test the lifetime inside the application's window/device scope. No graphics,
// audio or session backend is opened. The file tests run in a fresh directory.
CRenderer g_Renderer;
CTextureManager g_TextureManager;
TextureHandle g_FrameRateTexture;
ResourceHandle g_SystemSounds[128];
SoundManager g_SoundManager;
StreamManager g_Streams;

namespace {

std::string order;
int sound_releases;
int switches;
bool fullscreen;

LRESULT CALLBACK Message(HWND window, UINT message, WPARAM key, LPARAM info) {
    if (message == WM_SYSKEYDOWN) {
        assert(key == VK_RETURN && !info);
        ++switches;
        return 0;
    }
    return DefWindowProcA(window, message, key, info);
}

DWORD WINAPI FinishScene(void*) {
    return 0;
}

struct Display : SessionFixture {
    ~Display() {
        order += " delete";
    }
};

void CheckTables() {
    const char* names[] = {
        "reimu", "marisa", "sakuya", "alice", "patchouli", "youmu", "remilia", "yuyuko",
        "yukari", "suika", "udonge", "aya", "komachi", "iku", "tenshi", "sanae", "chirno",
        "meirin", "utsuho", "suwako"
    };
    assert(g_CharacterNames.size() == 21);
    assert(g_CharacterStages.size() == 21 && g_CharacterTracks.size() == 21);
    for (int i = 0; i < kPlayableCharacters; ++i) {
        assert(!strcmp(CharacterName(i), names[i]));
        assert(g_CharacterStages.count(i) && g_CharacterTracks.count(i));
    }
    assert(!g_CharacterNames.count(kPlayableCharacters));
    assert(!strcmp(CharacterName(kNamazu), "namazu"));
    assert(g_CharacterStages[kRemilia] == 16 && g_CharacterTracks[kRemilia] == 17);
    assert(g_CharacterStages[kNamazu] == 38 && g_CharacterTracks[kNamazu] == 35);
    assert(g_WeatherEffects.size() == 22);
    assert(g_WeatherEffects[9] == 190 && g_WeatherEffects[10] == 210);
    assert(g_WeatherEffects[21] == 320);
    assert(g_QuietTracks.size() == 25);
    assert(g_QuietTracks.count(ResourceKey("data/bgm/st22.ogg", 17)));
    assert(!g_QuietTracks.count(ResourceKey("data/bgm/st30.ogg", 17)));
}

void CheckBindings(int pads) {
    assert(g_Keyboard.watched.size() == 13);
    assert(g_Keyboard.watched[0] == DIK_ESCAPE && g_Keyboard.watched[12] == DIK_F12);
    const InputBindings& keys = g_KeyboardInput.bindings;
    assert(keys.device == kKeyboardDevice);
    assert(keys.keys[kBindUp] == DIK_UP && keys.keys[kBindRight] == DIK_RIGHT);
    assert(keys.keys[kFirstButtonBinding] == DIK_Z);
    assert(keys.keys[kFirstButtonBinding + 6] == DIK_ESCAPE);
    assert(!keys.keys[kFirstButtonBinding + 7]);
    assert(g_MenuInput.sources.size() == pads + 1);
    assert(g_MenuInput.sources.front() == &g_KeyboardInput);
    assert(g_Gamepads.size() == pads);
    for (int i = 0; i < pads; ++i) {
        assert(g_MenuInput.sources[i + 1] == &g_Gamepads[i]);
        assert(g_Gamepads[i].bindings.device == i);
        for (int button = 0; button < 7; ++button) {
            assert(g_Gamepads[i].bindings.keys[kFirstButtonBinding + button] == button);
        }
    }
    for (int i = 0; i < 2; ++i) {
        assert(!g_PlayerInputs[i] && g_PlayerDevices[i] == kNoDevice);
    }
}

void Run(int pads, bool exclusive) {
    order.clear();
    switches = sound_releases = 0;
    fullscreen = exclusive;
    g_DirectInput.pad_count = pads;
    g_PlayerInputs[0] = g_PlayerInputs[1] = &g_KeyboardInput;
    g_PlayerDevices[0] = g_PlayerDevices[1] = kKeyboardDevice;
    g_GraphicsDevice.presentation.Windowed = !exclusive;
    InitializeGame();
    assert(order == "menus effects profiles cards progress music sound");
    assert(switches == (exclusive ? 1 : 0));
    CheckTables();
    CheckBindings(pads);

    order.clear();
    g_FrameRateTexture = 80;
    for (int i = 0; i < 128; ++i)
        g_SystemSounds[i] = i + 100;
    if (exclusive) {
        Display* display = new Display;
        display->name_textures[0] = 70;
        display->name_textures[1] = 71;
        g_Network = display;
    }
    g_Config.fullscreen = !exclusive;
    assert(g_SceneWorker.Start(FinishScene, 0));
    ShutdownGame();
    assert(!g_Network && !g_SceneWorker.handle);
    assert(!g_PlayerProfiles[0].name_texture && !g_PlayerProfiles[1].name_texture);
    assert(sound_releases == 128 && switches == (exclusive ? 2 : 0));
    assert(order == std::string(exclusive ? "save stop left right delete" : "save") +
                    " common menus cards effects first second fps");
    GameConfig saved;
    assert(saved.Load());
    assert(saved.fullscreen == exclusive);
    assert(saved.player_one == "alpha.pf" && saved.player_two == "beta.pf");
    // The application normally destroys these borrowed pointers at process exit.
    g_MenuInput.sources.clear();
}

} // namespace

bool InitializeMenus(CInputManager* manager) {
    assert(manager == &g_MenuInput);
    order = "menus";
    return true;
}

bool InitializeSpriteEffects() {
    order += " effects";
    return true;
}

void LoadPlayerProfiles() {
    order += " profiles";
    g_Config.fullscreen = fullscreen;
    g_Config.music_volume = 75;
    g_Config.sound_volume = 42;
    g_PlayerProfiles[0].name_texture = 60;
    g_PlayerProfiles[1].name_texture = 61;
    g_PlayerProfiles[0].file_name = "alpha.pf";
    g_PlayerProfiles[1].file_name = "beta.pf";
}

bool CardReader::LoadSystemCards(unsigned char r, unsigned char g, unsigned char b) {
    assert(this == &g_CardReader && r == 255 && g == 96 && b == 96);
    order += " cards";
    return true;
}

bool GameProgress::Load() {
    assert(GetFileAttributesA("profile") == FILE_ATTRIBUTE_DIRECTORY);
    assert(GetFileAttributesA("replay") == FILE_ATTRIBUTE_DIRECTORY);
    order += " progress";
    return true;
}

void ReportFatalError(const char*, const char*) { assert(false); }

void StreamManager::SetVolume(float gain) {
    assert(gain == MasterVolume(75));
    order += " music";
}

void SetSoundVolume(int percent) {
    assert(percent == 42);
    order += " sound";
}

void GameProgress::Save() {
    assert(!g_SceneWorker.handle);
    order += "save";
}

void CNetworkUDP::Stop() { order += " stop"; }
void DestroyCommonManagers() { order += " common"; }
void ShutdownMenus() { order += " menus"; }
void CardReader::ReleaseSystemCards() { order += " cards"; }
void ReleaseSpriteEffects() { order += " effects"; }

bool CTextureManager::Release(TextureHandle id) {
    switch (id.value) {
    case 60: order += " first"; break;
    case 61: order += " second"; break;
    case 70: order += " left"; break;
    case 71: order += " right"; break;
    case 80: order += " fps"; break;
    default: assert(false);
    }
    return true;
}

bool SoundManager::Release(ResourceHandle id) {
    assert(id == 100 + sound_releases);
    ++sound_releases;
    return true;
}

void CTextureManager::Bind(TextureHandle, unsigned) { assert(false); }
void CTextureManager::GetSize(TextureHandle, unsigned*, unsigned*) { assert(false); }
template<> CHandleManagerEx<BgmBuffer>::~CHandleManagerEx() { assert(entries.empty()); }
CDSBuffer::CDSBuffer() : buffer(0), size(0) {}
CDSBuffer::~CDSBuffer() {}
bool CDSBuffer::Create(WAVEFORMATEX*, DWORD) { return false; }
CDS3DBuffer::CDS3DBuffer() : spatial(0) {}
CDS3DBuffer::~CDS3DBuffer() {}
bool CDS3DBuffer::Create(WAVEFORMATEX*, DWORD) { return false; }

DWORD WINAPI LoadScene(void*) {
    assert(false);
    return 1;
}

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck*, int) {
    assert(false);
    return 0;
}

template<> IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle) {
    assert(false);
    return 0;
}

int main() {
    assert(g_CharacterStages.empty() && g_CharacterTracks.empty());
    assert(g_WeatherEffects.empty() && g_QuietTracks.empty());
    WNDCLASSA cls = {};
    cls.lpfnWndProc = Message;
    cls.hInstance = GetModuleHandleA(0);
    cls.lpszClassName = "StartupTest";
    assert(RegisterClassA(&cls));
    g_System.window = CreateWindowA(cls.lpszClassName, "", 0, 0, 0, 0, 0,
                                    HWND_MESSAGE, 0, cls.hInstance, 0);
    assert(g_System.window);

    Run(0, false);
    Run(3, true);
    assert(DestroyWindow(g_System.window));
    assert(UnregisterClassA(cls.lpszClassName, cls.hInstance));
    assert(RemoveDirectoryA("profile"));
    assert(RemoveDirectoryA("replay"));
    assert(DeleteFileA("config123.dat"));
    return 0;
}
