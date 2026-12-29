#include "game/startup.h"
#include "battle/cards.h"
#include "battle/weather.h"
#include "core/character_id.h"
#include "core/character_name.h"
#include "core/resource_key.h"
#include "effects/sprite_effects.h"
#include "framework/fatal_error.h"
#include "game/character_stage.h"
#include "input/controls.h"
#include "input/device_assignment.h"
#include "input/direct_input.h"
#include "input/menu.h"
#include "input/progress.h"
#include "io/game_config.h"
#include "io/profiles.h"
#include "io/system.h"
#include "sound/settings.h"
#include "sound/stream.h"
#include "sound/track_state.h"

#include <cstring>

namespace {

inline void AddMenuDevice(CInputManagerCluster& cluster, CInputManager* device) {
    cluster.sources.push_back(device);
}

} // namespace

void InitializeGame() {
    // The path table stores each letter one position after its ASCII value.
    char names[kPlayableCharacters][16] = {
        "sfjnv", "nbsjtb", "tblvzb", "bmjdf", "qbudipvmj",
        "zpvnv", "sfnjmjb", "zvzvlp", "zvlbsj", "tvjlb",
        "vepohf", "bzb", "lpnbdij", "jlv", "ufotij",
        "tbobf", "dijsop", "nfjsjo", "vutvip", "tvxblp",
    };
    for (int i = 0; i < kPlayableCharacters; ++i) {
        for (size_t j = 0; j < strlen(names[i]); ++j) {
            --names[i][j];
        }
        g_CharacterNames.insert(std::pair<int, std::string>(i, names[i]));
    }
    char boss[16] = "obnb{v";
    for (size_t j = 0; j < strlen(boss); ++j) {
        --boss[j];
    }
    g_CharacterNames.insert(std::pair<int, std::string>(kNamazu, boss));

    g_CharacterStages.insert(std::make_pair(kReimu, 10));
    g_CharacterStages.insert(std::make_pair(kMarisa, 11));
    g_CharacterStages.insert(std::make_pair(kSakuya, 12));
    g_CharacterStages.insert(std::make_pair(kAlice, 13));
    g_CharacterStages.insert(std::make_pair(kPatchouli, 14));
    g_CharacterStages.insert(std::make_pair(kYoumu, 15));
    g_CharacterStages.insert(std::make_pair(kRemilia, 16));
    g_CharacterStages.insert(std::make_pair(kYuyuko, 17));
    g_CharacterStages.insert(std::make_pair(kYukari, 10));
    g_CharacterStages.insert(std::make_pair(kSuika, 5));
    g_CharacterStages.insert(std::make_pair(kUdonge, 18));
    g_CharacterStages.insert(std::make_pair(kAya, 3));
    g_CharacterStages.insert(std::make_pair(kKomachi, 2));
    g_CharacterStages.insert(std::make_pair(kIku, 4));
    g_CharacterStages.insert(std::make_pair(kTenshi, 5));
    g_CharacterStages.insert(std::make_pair(kSanae, 31));
    g_CharacterStages.insert(std::make_pair(kChirno, 30));
    g_CharacterStages.insert(std::make_pair(kMeirin, 32));
    g_CharacterStages.insert(std::make_pair(kUtsuho, 34));
    g_CharacterStages.insert(std::make_pair(kSuwako, 31));
    g_CharacterStages.insert(std::make_pair(kNamazu, 38));

    g_CharacterTracks.insert(std::make_pair(kReimu, 40));
    g_CharacterTracks.insert(std::make_pair(kMarisa, 41));
    g_CharacterTracks.insert(std::make_pair(kSakuya, 12));
    g_CharacterTracks.insert(std::make_pair(kAlice, 42));
    g_CharacterTracks.insert(std::make_pair(kPatchouli, 43));
    g_CharacterTracks.insert(std::make_pair(kYoumu, 14));
    g_CharacterTracks.insert(std::make_pair(kRemilia, 17));
    g_CharacterTracks.insert(std::make_pair(kYuyuko, 16));
    g_CharacterTracks.insert(std::make_pair(kYukari, 18));
    g_CharacterTracks.insert(std::make_pair(kSuika, 19));
    g_CharacterTracks.insert(std::make_pair(kUdonge, 20));
    g_CharacterTracks.insert(std::make_pair(kAya, 21));
    g_CharacterTracks.insert(std::make_pair(kKomachi, 22));
    g_CharacterTracks.insert(std::make_pair(kIku, 4));
    g_CharacterTracks.insert(std::make_pair(kTenshi, 5));
    g_CharacterTracks.insert(std::make_pair(kSanae, 30));
    g_CharacterTracks.insert(std::make_pair(kChirno, 31));
    g_CharacterTracks.insert(std::make_pair(kMeirin, 32));
    g_CharacterTracks.insert(std::make_pair(kUtsuho, 33));
    g_CharacterTracks.insert(std::make_pair(kSuwako, 34));
    g_CharacterTracks.insert(std::make_pair(kNamazu, 35));

    g_WeatherEffects.insert(std::make_pair(0, 100));
    g_WeatherEffects.insert(std::make_pair(1, 110));
    g_WeatherEffects.insert(std::make_pair(2, 120));
    g_WeatherEffects.insert(std::make_pair(3, 130));
    g_WeatherEffects.insert(std::make_pair(4, 140));
    g_WeatherEffects.insert(std::make_pair(5, 150));
    g_WeatherEffects.insert(std::make_pair(6, 160));
    g_WeatherEffects.insert(std::make_pair(7, 170));
    g_WeatherEffects.insert(std::make_pair(8, 180));
    g_WeatherEffects.insert(std::make_pair(9, 190));
    // The effect sequence skips 200.
    g_WeatherEffects.insert(std::make_pair(10, 210));
    g_WeatherEffects.insert(std::make_pair(11, 220));
    g_WeatherEffects.insert(std::make_pair(12, 230));
    g_WeatherEffects.insert(std::make_pair(13, 240));
    g_WeatherEffects.insert(std::make_pair(14, 250));
    g_WeatherEffects.insert(std::make_pair(15, 260));
    g_WeatherEffects.insert(std::make_pair(16, 270));
    g_WeatherEffects.insert(std::make_pair(17, 280));
    g_WeatherEffects.insert(std::make_pair(18, 290));
    g_WeatherEffects.insert(std::make_pair(19, 300));
    g_WeatherEffects.insert(std::make_pair(20, 310));
    g_WeatherEffects.insert(std::make_pair(21, 320));

    // These tracks are attenuated to 90% by the playback manager.
    char tracks[][MAX_PATH] = {
        "data/bgm/op.ogg", "data/bgm/ta02.ogg", "data/bgm/ta08.ogg", "data/bgm/ta07.ogg",
        "data/bgm/sr.ogg", "data/bgm/st00.ogg", "data/bgm/st01.ogg", "data/bgm/st02.ogg",
        "data/bgm/st03.ogg", "data/bgm/st04.ogg", "data/bgm/st05.ogg", "data/bgm/st06.ogg",
        "data/bgm/st10.ogg", "data/bgm/st11.ogg", "data/bgm/st12.ogg", "data/bgm/st13.ogg",
        "data/bgm/st14.ogg", "data/bgm/st15.ogg", "data/bgm/st16.ogg", "data/bgm/st17.ogg",
        "data/bgm/st18.ogg", "data/bgm/st19.ogg", "data/bgm/st20.ogg", "data/bgm/st21.ogg",
        "data/bgm/st22.ogg",
    };
    for (size_t i = 0; i < sizeof(tracks) / sizeof(tracks[0]); ++i) {
        g_QuietTracks.insert(ResourceKey(tracks[i]));
    }

    g_Keyboard.Reset();
    g_Keyboard.Watch(DIK_ESCAPE);
    g_Keyboard.Watch(DIK_F1);
    g_Keyboard.Watch(DIK_F2);
    g_Keyboard.Watch(DIK_F3);
    g_Keyboard.Watch(DIK_F4);
    g_Keyboard.Watch(DIK_F5);
    g_Keyboard.Watch(DIK_F6);
    g_Keyboard.Watch(DIK_F7);
    g_Keyboard.Watch(DIK_F8);
    g_Keyboard.Watch(DIK_F9);
    g_Keyboard.Watch(DIK_F10);
    g_Keyboard.Watch(DIK_F11);
    g_Keyboard.Watch(DIK_F12);

    InputBindings bindings;
    memset(&bindings, 0, sizeof(bindings));
    bindings.device = kKeyboardDevice;
    bindings.keys[kBindUp] = DIK_UP;
    bindings.keys[kBindDown] = DIK_DOWN;
    bindings.keys[kBindLeft] = DIK_LEFT;
    bindings.keys[kBindRight] = DIK_RIGHT;
    bindings.keys[kFirstButtonBinding + 0] = DIK_Z;
    bindings.keys[kFirstButtonBinding + 1] = DIK_X;
    bindings.keys[kFirstButtonBinding + 2] = DIK_C;
    bindings.keys[kFirstButtonBinding + 3] = DIK_A;
    bindings.keys[kFirstButtonBinding + 4] = DIK_S;
    bindings.keys[kFirstButtonBinding + 5] = DIK_D;
    bindings.keys[kFirstButtonBinding + 6] = DIK_ESCAPE;
    g_KeyboardInput.SetBindings(bindings);
    AddMenuDevice(g_MenuInput, &g_KeyboardInput);

    // Slot 7 stays at zero on both input types.
    memset(&bindings, 0, sizeof(bindings));
    bindings.keys[kFirstButtonBinding + 0] = 0;
    bindings.keys[kFirstButtonBinding + 1] = 1;
    bindings.keys[kFirstButtonBinding + 2] = 2;
    bindings.keys[kFirstButtonBinding + 3] = 3;
    bindings.keys[kFirstButtonBinding + 4] = 4;
    bindings.keys[kFirstButtonBinding + 5] = 5;
    bindings.keys[kFirstButtonBinding + 6] = 6;
    g_Gamepads.assign(g_DirectInput.pad_count, CInputManagerEx());
    for (size_t i = 0; i < g_Gamepads.size(); ++i) {
        bindings.device = static_cast<signed char>(i);
        g_Gamepads[i].SetBindings(bindings);
        AddMenuDevice(g_MenuInput, &g_Gamepads[i]);
    }

    ClearDevice(0);
    ClearDevice(1);
    InitializeMenus(&g_MenuInput);
    InitializeSpriteEffects();
    LoadPlayerProfiles();
    g_CardReader.LoadSystemCards(255, 96, 96);

    if (GetFileAttributesA("profile") == INVALID_FILE_ATTRIBUTES &&
        !CreateDirectoryA("profile", 0)) {
        ReportFatalError("Error", "profileフォルダの生成に失敗");
    }
    if (GetFileAttributesA("replay") == INVALID_FILE_ATTRIBUTES &&
        !CreateDirectoryA("replay", 0)) {
        ReportFatalError("Error", "replayフォルダの生成に失敗");
    }

    g_GameProgress.Load();
    if (g_Config.fullscreen) {
        SendMessageA(g_System.window, WM_SYSKEYDOWN, VK_RETURN, 0);
    }
    g_Streams.SetVolume(MasterVolume(g_Config.music_volume));
    SetSoundVolume(g_Config.sound_volume);
}
