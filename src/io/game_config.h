#pragma once

#include "layout.h"

#include <deque>
#include <string>

// Standalone mode means the TH105 content is unavailable.
void SetStandalone(bool standalone);
bool IsStandalone();
unsigned int GameVersion();

struct GameConfig {
    GameConfig();
    // Only load trusted game files. The original assumes complete, valid lengths.
    bool Load();
    void Save();

    // The VC8 build constructs and destroys both views of the profile pair.
    union {
        struct {
            std::string player_one;
            std::string player_two;
        };
        struct {
            std::string profiles[2];
        };
    };

    int host_port;
    unsigned short address[4];
    int client_port;
    std::deque<std::string> history;

    unsigned char unknown_5c;
    unsigned char unknown_5d;
    unsigned char unknown_5e;
    int unknown_60;
    int difficulty;
    int music_volume;
    int sound_volume;
    bool fullscreen;
    signed char frame_skip;
    bool show_fps;
    signed char replay_save_mode;
};

TH123_SIZE(GameConfig, 0x74);
TH123_OFFSET(GameConfig, history, 0x48);
TH123_OFFSET(GameConfig, music_volume, 0x68);
TH123_OFFSET(GameConfig, fullscreen, 0x70);

extern GameConfig g_Config;
GameConfig* GetGameConfig();
