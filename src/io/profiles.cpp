#include "io/profiles.h"
#include "input/profile.h"
#include "io/game_config.h"

static void LoadOrCreate(PlayerProfile& profile, const char* filename) {
    if (!profile.Load(filename)) {
        profile.ResetDefaults();
        profile.Save(filename);
    }
}

static void UpdatePlayerNames() {
    g_PlayerProfiles[0].CreateNameTexture(160, 160, 255);
    g_PlayerProfiles[1].CreateNameTexture(255, 128, 128);
}

void EnsureDefaultProfiles() {
    PlayerProfile profile;
    LoadOrCreate(profile, "profile1p.pf");
    LoadOrCreate(profile, "profile2p.pf");
}

void ReloadPlayerProfiles() {
    if (!g_PlayerProfiles[0].Reload()) {
        LoadOrCreate(g_PlayerProfiles[0], "profile1p.pf");
    }
    if (!g_PlayerProfiles[1].Reload()) {
        LoadOrCreate(g_PlayerProfiles[1], "profile2p.pf");
    }
    UpdatePlayerNames();
}

void LoadPlayerProfiles() {
    g_Config.Load();
    if (!g_PlayerProfiles[0].Load(g_Config.player_one.c_str())) {
        LoadOrCreate(g_PlayerProfiles[0], "profile1p.pf");
    }
    if (!g_PlayerProfiles[1].Load(g_Config.player_two.c_str())) {
        LoadOrCreate(g_PlayerProfiles[1], "profile2p.pf");
    }
    UpdatePlayerNames();
}

void SavePlayerSelection() {
    g_Config.player_one = g_PlayerProfiles[0].file_name;
    g_Config.player_two = g_PlayerProfiles[1].file_name;
    g_Config.Save();
}
