#include "io/game_config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

static const char* kConfigName = "config123.dat";

static void CheckDefaults() {
    assert(GetGameConfig() == &g_Config);
    assert(g_Config.player_one == "Profile1P.dat");
    assert(g_Config.player_two == "Profile2P.dat");
    assert(g_Config.host_port == 10800 && g_Config.client_port == 10800);
    assert(g_Config.address[0] == 192 && g_Config.address[1] == 168);
    assert(g_Config.address[2] == 0 && g_Config.address[3] == 1);
    assert(g_Config.history.empty());
    assert(g_Config.difficulty == 1 && g_Config.music_volume == 100 && g_Config.sound_volume == 100);
    assert(!g_Config.fullscreen && !g_Config.frame_skip && !g_Config.show_fps);
    assert(g_Config.replay_save_mode == 4);
    assert(!g_Config.Load());
}

static unsigned int StoredVersion() {
    FILE* file = fopen(kConfigName, "rb");
    assert(file);
    unsigned int version;
    assert(fread(&version, sizeof(version), 1, file) == 1);
    assert(fclose(file) == 0);
    return version;
}

static void CheckVersion() {
    assert(IsStandalone() && GameVersion() == 0x100d2);
    SetStandalone(false);
    assert(!IsStandalone() && GameVersion() == 210);
    g_Config.Save();
    assert(StoredVersion() == 210);
    SetStandalone(true);
    assert(IsStandalone() && GameVersion() == 0x100d2);
    g_Config.Save();
    assert(StoredVersion() == 0x100d2);
    assert(DeleteFileA(kConfigName));
}

static void CheckSettings() {
    // Use both views of the profile pair with strings beyond VC8's inline capacity.
    GameConfig source;
    source.profiles[0] = std::string(80, 'A') + ".pf";
    source.player_two = std::string(42, 'b') + ".pf";
    source.unknown_5c = 0;
    source.unknown_5e = 0;
    source.difficulty = 3;
    source.music_volume = 55;
    source.sound_volume = 15;
    source.fullscreen = true;
    source.frame_skip = 1;
    source.show_fps = true;
    source.replay_save_mode = 2;
    for (int i = 0; i < 12; ++i) {
        source.history.push_back(std::string(10 + i * 20, 'a' + i));
    }
    source.Save();

    GameConfig loaded;
    assert(loaded.Load());
    assert(loaded.player_one == source.profiles[0]);
    assert(loaded.profiles[1] == source.player_two);
    assert(loaded.history.size() == 10);
    for (int i = 0; i < 10; ++i) {
        assert(loaded.history[i] == source.history[i]);
    }
    assert(!loaded.unknown_5c && loaded.unknown_5d && !loaded.unknown_5e);
    assert(loaded.difficulty == 3 && loaded.music_volume == 55 && loaded.sound_volume == 15);
    assert(loaded.fullscreen && loaded.frame_skip == 1 && loaded.show_fps);
    assert(loaded.replay_save_mode == 2);

    // A zero-length name retains the previous value. New history accumulates on reload.
    source.player_two.clear();
    source.history.clear();
    source.history.push_back("");
    source.history.push_back("next");
    source.Save();
    assert(loaded.Load());
    assert(loaded.player_two == std::string(42, 'b') + ".pf");
    assert(loaded.history.size() == 11 && loaded.history.back() == "next");
    assert(DeleteFileA(kConfigName));
}

static unsigned int ReadCount(FILE* file) {
    unsigned int count;
    assert(fread(&count, sizeof(count), 1, file) == 1);
    return count;
}

static void CheckLengthLimits() {
    GameConfig source;
    source.player_one.assign(300, 'a');
    source.player_two.clear();
    source.history.push_back(std::string(1100, 'b'));
    source.Save();

    // Exact-limit fields do not contain a terminator. Inspect output with stdio.
    FILE* file = fopen(kConfigName, "rb");
    assert(file);
    assert(ReadCount(file) == GameVersion());
    assert(ReadCount(file) == MAX_PATH);
    for (int i = 0; i < MAX_PATH; ++i) {
        assert(fgetc(file) == 'a');
    }
    assert(ReadCount(file) == 0);
    assert(fseek(file, 16, SEEK_CUR) == 0);
    assert(ReadCount(file) == 1 && ReadCount(file) == 1024);
    for (int i = 0; i < 1024; ++i) {
        assert(fgetc(file) == 'b');
    }
    assert(fclose(file) == 0);
    assert(DeleteFileA(kConfigName));
}

static void CheckRetailSettings() {
    assert(MoveFileA("fixture.bin", kConfigName));
    assert(StoredVersion() == 0x100d2);
    GameConfig config;
    assert(config.Load());
    assert(config.player_one == "profile1p.pf" && config.player_two == "profile2p.pf");
    assert(config.history.empty());
    assert(config.difficulty == 1 && config.music_volume == 100 && config.sound_volume == 100);
    assert(DeleteFileA(kConfigName));
    config.Save();
    assert(MoveFileA(kConfigName, "roundtrip.bin"));
}

int main(int argc, char** argv) {
    assert(GetFileAttributesA(kConfigName) == INVALID_FILE_ATTRIBUTES);
    CheckDefaults();
    CheckVersion();
    CheckSettings();
    CheckLengthLimits();
    if (argc == 2 && strcmp(argv[1], "--fixture") == 0) {
        CheckRetailSettings();
    }
    return 0;
}
