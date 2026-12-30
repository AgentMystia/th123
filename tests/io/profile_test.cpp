#include "input/profile.h"
#include "core/character_name.h"
#include "../support/profile_graphics.h"
#include "io/text_resource.h"
#include "io/game_config.h"
#include "io/profiles.h"

#include <assert.h>
#include <stdio.h>
#include <stdexcept>
#include <string.h>

// Exercise the real CSV parser, including the final line terminator.
static int loads;

bool __fastcall TextResource::Open(const char* path) {
    assert(strcmp(path, "data/csv/test_character/deck.csv") == 0);
    ++loads;
    std::string contents;
    for (int i = 0; i < 21; ++i) {
        char value[16];
        sprintf_s(value, sizeof(value), "%d%c", 0x10000 + 300 + i, i == 20 ? '\n' : ',');
        contents += value;
    }
    size = contents.size();
    text = new char[size + 1];
    memcpy(text, contents.c_str(), size + 1);
    return true;
}

static int names_drawn;

void PlayerProfile::CreateNameTexture(unsigned char r, unsigned char g, unsigned char b) {
    if (names_drawn % 2 == 0) {
        assert(this == &g_PlayerProfiles[0] && r == 160 && g == 160 && b == 255);
    } else {
        assert(this == &g_PlayerProfiles[1] && r == 255 && g == 128 && b == 128);
    }
    ++names_drawn;
}

static void CheckDefaultDeck() {
    PlayerProfile profile;
    assert(!profile.LoadDefaultDeck(0, 3));
    assert(loads == 0);
    g_CharacterNames[3] = "test_character";
    CardDeck cards(30, -1);
    assert(profile.LoadDefaultDeck(&cards, 3) == &cards);
    assert(loads == 1 && cards.size() == 20);
    for (int i = 0; i < 20; ++i) {
        assert(cards[i] == 300 + i);
    }
    try {
        cards.at(cards.size());
        assert(false);
    } catch (const std::exception& error) {
        const std::out_of_range* bounds = dynamic_cast<const std::out_of_range*>(&error);
        assert(bounds && dynamic_cast<const std::logic_error*>(&error));
        std::out_of_range copy(*bounds);
        assert(copy.what()[0] && !strcmp(copy.what(), error.what()));
    }
}

static void CheckPlayerSelection() {
    for (int i = 0; i < PlayerProfile::kCharacters; ++i) {
        g_CharacterNames[i] = "test_character";
    }
    loads = 0;
    EnsureDefaultProfiles();
    assert(loads == 160);
    EnsureDefaultProfiles();
    assert(loads == 160);

    // One file is absent. Preserve player one's changes, regenerate only player two.
    g_Config.player_one = "profile1p.pf";
    g_Config.player_two = "not_found.pf";
    g_Config.Save();
    assert(DeleteFileA("profile/profile2p.pf"));
    LoadPlayerProfiles();
    assert(names_drawn == 2 && loads == 240);
    assert(g_PlayerProfiles[0].file_name == "profile1p.pf");
    assert(g_PlayerProfiles[1].file_name == "profile2p.pf");
    assert(g_PlayerProfiles[1].decks[19][3][19] == 319);

    g_PlayerProfiles[0].decks[0][1][2] = 42;
    assert(g_PlayerProfiles[0].Save("chosen.pf"));
    SavePlayerSelection();
    GameConfig saved;
    assert(saved.Load());
    assert(saved.player_one == "chosen.pf" && saved.player_two == "profile2p.pf");

    g_PlayerProfiles[0].decks[0][1][2] = 50;
    ReloadPlayerProfiles();
    assert(names_drawn == 4 && loads == 240);
    assert(g_PlayerProfiles[0].decks[0][1][2] == 42);
    assert(DeleteFileA("profile/chosen.pf"));
    ReloadPlayerProfiles();
    assert(names_drawn == 6 && loads == 240);
    assert(g_PlayerProfiles[0].file_name == "profile1p.pf");
    assert(g_PlayerProfiles[0].decks[0][1][2] == 302);
    assert(DeleteFileA("profile/profile1p.pf"));
    assert(DeleteFileA("profile/profile2p.pf"));
    assert(DeleteFileA("config123.dat"));
}

// Read the on-disk layout independently of CFileReader and the profile loader.
static void CheckFile(const PlayerProfile& source) {
    FILE* file = fopen("profile/test.pf", "rb");
    assert(file);
    unsigned char bindings[0x34];
    assert(fread(bindings, 1, sizeof(bindings), file) == sizeof(bindings));
    assert(memcmp(&source.keyboard, bindings, sizeof(bindings)) == 0);
    assert(fread(bindings, 1, sizeof(bindings), file) == sizeof(bindings));
    assert(memcmp(&source.gamepad, bindings, sizeof(bindings)) == 0);
    assert(fgetc(file) == source.controller.control_option);
    assert(fgetc(file) == 0xff);
    for (int character = 0; character < 20; ++character) {
        for (int slot = 0; slot < 4; ++slot) {
            const CardDeck& deck = source.decks[character][slot];
            int count = fgetc(file);
            assert(count == static_cast<int>(deck.size()));
            for (int i = 0; i < count; ++i) {
                assert(fgetc(file) == (deck[i] & 0xff));
                assert(fgetc(file) == (static_cast<unsigned short>(deck[i]) >> 8));
            }
        }
    }
    assert(fgetc(file) == EOF && feof(file));
    assert(fclose(file) == 0);
}

static void CheckRoundTrip() {
    PlayerProfile source;
    assert(!source.Save());
    assert(!source.Load("absent.pf"));
    assert(source.file_name.empty());
    memset(&source.keyboard, 0, sizeof(source.keyboard));
    memset(&source.gamepad, 0, sizeof(source.gamepad));
    source.keyboard.device = kKeyboardDevice;
    source.gamepad.device = 2;
    source.selected_device = kKeyboardDevice;
    source.controller.control_option = 1;

    for (int character = 0; character < 20; ++character) {
        for (int slot = 0; slot < 4; ++slot) {
            for (int i = 0; i < character + slot; ++i) {
                source.decks[character][slot].push_back((character << 9) | (slot << 6) | i);
            }
        }
    }

    assert(source.Save("test.pf"));
    assert(source.display_name == "test");
    CheckFile(source);

    PlayerProfile loaded;
    loaded.decks[0][0].push_back(42);
    assert(loaded.Load("test.pf"));
    assert(loaded.display_name == "test" && loaded.file_name == "test.pf");
    assert(loaded.controller.control_option == 1 && loaded.selected_device == kKeyboardDevice);
    assert(loaded.gamepad.device == 2 && loaded.keyboard.device == kKeyboardDevice);
    for (int character = 0; character < 20; ++character) {
        for (int slot = 0; slot < 4; ++slot) {
            assert(loaded.decks[character][slot] == source.decks[character][slot]);
        }
    }
    source.decks[19][3].clear();
    assert(source.Save());
    assert(loaded.Reload());
    assert(loaded.decks[19][3].empty());
    CheckFile(source);
}

static void CheckDisplayName() {
    PlayerProfile profile;
    profile.file_name = std::string(23, 'x') + "\x82\xa0yz.pf";
    profile.UpdateDisplayName();
    assert(profile.display_name == std::string(23, 'x') + "\x82\xa0");
    profile.file_name = std::string(25, 'a') + ".pf";
    profile.UpdateDisplayName();
    assert(profile.display_name == std::string(24, 'a'));
}

static void CheckRetailProfile() {
    assert(MoveFileA("fixture.bin", "profile/original.pf"));
    PlayerProfile player;
    assert(player.Load("original.pf"));
    for (int character = 0; character < 20; ++character) {
        for (int slot = 0; slot < 4; ++slot) {
            assert(player.decks[character][slot].size() == 20);
        }
    }
    assert(player.Save("roundtrip.pf"));
    assert(MoveFileA("profile/roundtrip.pf", "roundtrip.bin"));
    assert(DeleteFileA("profile/original.pf"));
}

int main(int argc, char** argv) {
    // Do not run in an existing profile directory, even when invoked by hand.
    assert(CreateDirectoryA("profile", 0));
    assert(GetFileAttributesA("config123.dat") == INVALID_FILE_ATTRIBUTES);
    CheckDefaultDeck();
    CheckPlayerSelection();
    CheckRoundTrip();
    CheckDisplayName();
    if (argc == 2 && strcmp(argv[1], "--fixture") == 0) {
        CheckRetailProfile();
    }
    assert(DeleteFileA("profile/test.pf"));
    assert(RemoveDirectoryA("profile"));
    return 0;
}
