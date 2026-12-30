#define CINTERFACE
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/file_list.h"
#include "input/font.h"
#include "input/menu_assets.h"
#include "input/menu_practice.h"
#include "input/story_results.h"
#include "input/profile.h"
#include "input/profile_keys.h"
#include "input/text_field.h"
#include "battle/practice.h"
#include "framework/scenes.h"
#include "graphics/device.h"
#include "graphics/renderer.h"
#include "core/sound.h"
#include "core/handle_manager_impl.h"
#include "io/profiles.h"
#include "../graphics/effect_api.h"
#include <assert.h>
#include <string.h>

#include "../graphics/device_log.h"

signed char g_PlayerDevices[2] = { kNoDevice, kNoDevice };
CInputManager* g_PlayerInputs[2] = {};

static int default_decks;
static int saved;
static int creation_attempts;
static unsigned last_cue;

void PlaySystemSound(unsigned id) {
    last_cue = id;
}

// TestSelectMenu supplies one file in the isolated profile directory.
void EnsureDefaultProfiles() {
    assert(false);
}

CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck* deck, int character) {
    if (!deck) {
        return NULL;
    }
    assert(deck->empty());
    assert((default_decks / kDeckSlots) % kCharacters == character);
    ++default_decks;
    deck->push_back(static_cast<short>(character));
    return deck;
}

bool PlayerProfile::Save(const char* name) {
    if (!name) {
        ++saved;
        return true;
    }
    ++creation_attempts;
    assert(selected_device == kKeyboardDevice && decks[19][3].front() == 19);
    if (!strcmp(name, "example.pf")) {
        return false;
    }
    assert(!strcmp(name, "fresh.pf"));
    HANDLE file = CreateFileA("profile/fresh.pf", GENERIC_WRITE, 0, NULL, CREATE_NEW, 0, NULL);
    assert(file != INVALID_HANDLE_VALUE);
    return CloseHandle(file) != FALSE;
}

// Synthetic layouts use the same object types, IDs and lookup paths as menu files.
static const int gear_sizes[] = { 50, 51, 70, 71, 100, 101, 150, 151, 300, 301, 350, 351 };
static const unsigned gear_size_count = sizeof(gear_sizes) / sizeof(gear_sizes[0]);

static CDesignSprite* AddSprite(CDesignBase& design, unsigned id) {
    CDesignSprite* sprite = new CDesignSprite;
    sprite->position.x = 10.0f;
    sprite->position.y = 20.0f;
    sprite->visible = false;
    design.objects.push_back(sprite);
    design.by_id[id] = sprite;
    return sprite;
}

static void AddDeckNumber(CDesignBase& design, unsigned id) {
    CDesignNumber* number = new CDesignNumber;
    design.objects.push_back(number);
    design.by_id[id] = number;
}

void CDesignBase::Load(const char* path) {
    if (this == &g_UpperGears || this == &g_LowerGears) {
        bool upper = this == &g_UpperGears;
        const char* expected = upper ? "data/menu/gear/gearUpper.dat"
                                     : "data/menu/gear/gearLower.dat";
        assert(strcmp(path, expected) == 0);
        int first = upper ? 0 : kUpperGearCount;
        int end = upper ? kUpperGearCount : kGearCount;
        for (int i = first; i < end; ++i) {
            unsigned id = (upper ? 100 : 200) + i - first;
            CDesignSprite* gear = AddSprite(*this, id);
            gear->sprite.width = static_cast<float>(gear_sizes[i % gear_size_count]);
        }
        if (!upper) {
            AddSprite(*this, 300);
            AddSprite(*this, 301);
        }
        cursor = objects.begin();
    } else if (this == &g_DialogDesign) {
        assert(strcmp(path, "data/menu/menuWindow.dat") == 0);
        AddSprite(*this, 21);
        AddSprite(*this, 122);
        AddSprite(*this, 123);
        AddSprite(*this, 222);
        AddSprite(*this, 223);
    } else if (this == &g_ProfileSelection) {
        assert(strcmp(path, "data/menu/menuProfile.dat") == 0);
        AddSprite(*this, 100);
        AddSprite(*this, 101);
    } else if (this == &g_ProfilePanel) {
        assert(strcmp(path, "data/menu/menuProfileEdit.dat") == 0);
        AddSprite(*this, 100);
    } else if (strcmp(path, "data/menu/select/select.dat") == 0) {
        for (int id = 100; id <= 170; id += 10) {
            AddSprite(*this, id);
        }
    } else if (!strcmp(path, "data/scene/select/character/character.dat")) {
        const unsigned ids[] = { 100, 900, 800, 700, 720, 300, 600, 400, 1000, 710, 320, 310 };
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            AddSprite(*this, ids[i]);
            AddSprite(*this, ids[i] + 1);
        }
        AddSprite(*this, 500);
        AddSprite(*this, 11);
        cursor = objects.begin();
    } else if (!strcmp(path, "data/scene/select/bg/bg.dat")) {
        const unsigned ids[] = { 100, 200, 300, 500, 501, 502 };
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            AddSprite(*this, ids[i]);
        }
        cursor = objects.begin();
    } else if (!strcmp(path, "data/menu/menuBack.dat")) {
        cursor = objects.begin();
    } else if (strcmp(path, "data/scene/select/scenario/sc.dat") == 0) {
        const unsigned ids[] = { 200, 300, 400, 401, 500, 501, 502 };
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            AddSprite(*this, ids[i]);
        }
        cursor = objects.begin();
    } else if (strcmp(path, "data/scene/title/title.dat") == 0) {
        const unsigned ids[] = { 110, 120, 130, 140, 150, 200, 210, 300, 400, 410, 420 };
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            AddSprite(*this, ids[i]);
        }
    } else if (strcmp(path, "data/menu/continue/continue.dat") == 0) {
        return;
    } else if (strcmp(path, "data/menu/result/result.dat") == 0) {
        AddSprite(*this, 100);
    } else if (strcmp(path, "data/menu/practice/practice.dat") == 0) {
        const int counts[] = { 0, 1, 7, 4, 2, 5, 2, 4, 0, 0 };
        for (int row = 0; row < CMenuPractice::kRowCount; ++row) {
            AddSprite(*this, 1000 + row * 100);
            for (int i = 0; i < counts[row]; ++i) {
                AddSprite(*this, row * 100 + i);
            }
        }
    } else if (strcmp(path, "data/menu/config/config.dat") == 0) {
        const int counts[] = { 8, 4, 1, 1, 2, 2, 2, 5 };
        for (int group = 0; group < 8; ++group) {
            for (int i = 0; i < counts[group]; ++i) {
                AddSprite(*this, (group + 1) * 100 + i);
            }
        }
    } else if (!strncmp(path, "data/menu/battle/", 17)) {
        int count;
        if (!strcmp(path, "data/menu/battle/pausePractice.dat")) {
            count = 3;
        } else if (!strcmp(path, "data/menu/battle/pauseStory.dat")) {
            count = 4;
        } else {
            assert(!strcmp(path, "data/menu/battle/pause.dat"));
            count = 5;
        }
        for (int i = 0; i < count; ++i) {
            AddSprite(*this, 100 + i * 10);
        }
    } else if (!strcmp(path, "data/menu/connect/connect.dat")) {
        for (int id = 100; id <= 106; ++id) {
            AddSprite(*this, id);
        }
        cursor = objects.begin();
    } else if (!strcmp(path, "data/menu/musicroom/musicroom.dat")) {
        AddSprite(*this, 100);
        cursor = objects.begin();
    } else if (strcmp(path, "data/menu/replay/replay.dat") == 0) {
        for (int id = 100; id < 103; ++id) {
            AddSprite(*this, id);
        }
    } else if (strcmp(path, "data/profile/profile.dat") == 0) {
        AddSprite(*this, 20);
        for (int id = 100; id <= 106; ++id) {
            AddSprite(*this, id);
        }
    } else if (strcmp(path, "data/profile/deck1/deck1.dat") == 0) {
        for (int id = 100; id <= 120; ++id) {
            AddSprite(*this, id);
        }
    } else if (strcmp(path, "data/profile/deck2/deck2.dat") == 0) {
        for (int id = 100; id <= 106; ++id) {
            AddSprite(*this, id);
        }
        AddSprite(*this, 121);
        AddSprite(*this, 123);
        AddSprite(*this, 124);
        AddSprite(*this, 141);
        for (int id = 200; id < 205; ++id) {
            AddSprite(*this, id);
        }
        AddDeckNumber(*this, 130);
        AddDeckNumber(*this, 1001);
        AddDeckNumber(*this, 1002);
    } else {
        assert(strcmp(path, "data/profile/keyconfig/keyconfig.dat") == 0);
        AddSprite(*this, 100);
        AddSprite(*this, 103);
        AddSprite(*this, 120);
        AddSprite(*this, 121);
    }
}

struct Texture {
    unsigned width;
    unsigned height;
    IDirect3DTexture9* live;
};

static Texture textures[1024];
static unsigned next_texture;
static int name_height;
static std::string reward_text;
static std::string dialog_text;
static std::string replay_label;
static bool browsing_replays;
static bool testing_connect;

static TextureHandle NewTexture(unsigned width, unsigned height) {
    ++next_texture;
    assert(next_texture < sizeof(textures) / sizeof(textures[0]));
    Texture& texture = textures[next_texture];
    texture.width = width;
    texture.height = height;
    texture.live = &g_TestTexture;
    g_TextureManager.handles.generations.resize(next_texture + 1, 0);
    g_TextureManager.handles.entries.resize(next_texture + 1, NULL);
    g_TextureManager.handles.entries[next_texture] = &texture.live;
    return next_texture;
}

TextureHandle CTextureManager::Load(const char* path, unsigned* width, unsigned* height) {
    if (strstr(path, "/05a_selcha/")) {
        *width = *height = 32;
        return NewTexture(32, 32);
    }
    if (!strncmp(path, "data/scene/title/2_menu_moji", 28)) {
        *width = 256;
        *height = 288;
        return NewTexture(*width, *height);
    }
    if (width) {
        *width = 640;
        *height = 16;
        return NewTexture(640, 16);
    }
    return NewTexture(512, 512);
}

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned width,
                                          unsigned height, int*, int*) {
    if (width == 256 && height == 256 && testing_connect) {
        assert(font == &g_DialogFont && strstr(text, "<br>"));
    } else if (width == 256 && height == 256) {
        assert(font == &g_DialogFont && font->style.wrap && font->style.height == 14);
        assert(strstr(text, "<color FF8080>9</color>  /9 "));
    } else if (width == 220 && height == 256) {
        assert(font == &g_DialogFont && !strcmp(text, "Description"));
    } else if (width == 256) {
        assert(height == 64);
        assert(font->style.weight == FW_LIGHT && font->style.outline);
        assert(font->style.margin_y + font->style.height == 14);
        name_height = font->style.height;
    } else if (height == 256 && browsing_replays) {
        assert(width > 4 && strstr(text, "<br>"));
    } else if (height == 256) {
        size_t longest = 0;
        for (const char* first = text; *first;) {
            const char* end = strstr(first, "<br>");
            assert(end && end > first);
            longest = max(longest, static_cast<size_t>(end - first));
            first = end + 4;
        }
        assert(width == 7 * longest + 4);
    } else if (width == 512 && height == 512) {
        assert(font == &g_DialogFont);
        reward_text = text;
    } else {
        assert(width == 512 && height == 32);
        if (browsing_replays && font != &g_DialogFont) {
            replay_label = text;
        } else if (font == &g_DialogFont) {
            dialog_text = text;
        }
    }
    return NewTexture(width, height);
}

void CTextureManager::GetSize(TextureHandle texture, unsigned* width, unsigned* height) {
    assert(texture <= next_texture && textures[texture].live);
    *width = textures[texture].width;
    *height = textures[texture].height;
}

// The renderer binds the shared test texture. Release clears each slot independently.
template IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle);

static unsigned released_textures;

static ULONG WINAPI ReleaseTexture(IDirect3DTexture9* texture) {
    assert(texture == &g_TestTexture);
    ++released_textures;
    return 0;
}

void __stdcall GraphicsDevice::Unregister(IRestore*) {
    assert(false);
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9*, const void*, UINT, const D3DXMACRO*,
                                ID3DXInclude*, DWORD, ID3DXEffectPool*, ID3DXEffect**,
                                ID3DXBuffer**) {
    assert(false);
    return E_NOTIMPL;
}

static void TestMenuSetup() {
    assert(InitializeMenus(MenuInput()));
    assert(g_MenuController == &g_MenuInput);
    assert(g_DialogCursor.count == 2 && g_DialogCursor.axis == &g_MenuInput.held.horizontal);
    assert(g_ProfileAnchor->visible && g_ProfileSlots[0]->visible && g_ProfileSlots[1]->visible);
    assert(g_MenuCursors[kCursorLeft].transform.origin.x == 9.5f);
    assert(g_MenuDoors[1].transform.origin.x == 640.0f);

    // Start at a quarter turn, where the two arms have an exact integer offset.
    g_CursorPhase = 89.6f;
    AnimateMenu();
    assert(g_CursorPhase == 90.0f);
    const int teeth[] = { 12, 24, 24, 12, 12, 48, 48, 24, 24, 48, 48, 48 };
    for (int i = 0; i < kGearCount; ++i) {
        unsigned sample = i % gear_size_count;
        float half = gear_sizes[sample] * 0.5f;
        assert(g_GearTeeth[i] == teeth[sample] && g_Gears[i]->visible);
        assert(g_Gears[i]->position.x == half + 10 && g_Gears[i]->position.y == half + 20);
        assert(g_Gears[i]->sprite.transform.origin.x == half - 0.5f);
        assert(g_Gears[i]->sprite.transform.origin.y == half - 0.5f);
    }
    assert(g_Gears[20]->sprite.transform.rotation == 90.0f);
    assert(g_Gears[19]->sprite.transform.rotation == -90.0f);
    assert(g_Gears[1]->sprite.transform.rotation == 22.5f);
    assert(g_Gears[27]->sprite.transform.rotation == 22.5f);
    assert(g_Gears[38]->sprite.transform.rotation == -90.0f);
    assert(g_Gears[21]->sprite.transform.rotation == -5.625f);
    for (int i = 0; i < 2; ++i) {
        assert(g_GearArms[i]->visible);
        assert(g_GearArms[i]->offset.x == 43.0f && g_GearArms[i]->offset.y == 43.0f);
    }
}

static void TestDefaults(PlayerProfile& profile) {
    assert(profile.controller.manager == &profile.input);
    profile.decks[19][3].push_back(255);
    profile.ResetDefaults();
    assert(default_decks == 80);
    assert(profile.selected_device == kKeyboardDevice);
    assert(!profile.controller.control_option);
    const int keys[] = { DIK_UP, DIK_DOWN, DIK_LEFT, DIK_RIGHT,
                         DIK_Z, DIK_X, DIK_C, DIK_A, DIK_S, DIK_D, DIK_Q, 0 };
    assert(!memcmp(profile.keyboard.keys, keys, sizeof(keys)));
    for (int i = 0; i < 7; ++i) {
        assert(profile.gamepad.keys[kFirstButtonBinding + i] == i);
    }
    CardDeck copy;
    CardDeck* deck = profile.GetDeck(&copy, 19, 3);
    assert(copy.size() == 1 && copy[0] == 19);
    assert(deck == profile.GetDeck(NULL, 19, 3));
    copy.push_back(42);
    assert(deck->size() == 1 && deck->front() == 19);
    profile.SelectDevice(kKeyboardDevice);
    assert(profile.input.bindings.device == kKeyboardDevice);

    profile.file_name = std::string(25, 'x') + ".pf";
    profile.UpdateDisplayName();
    assert(profile.display_name == std::string(24, 'x'));
    profile.file_name = std::string(23, 'x') + "\x82\xa0z.pf";
    profile.UpdateDisplayName();
    assert(profile.display_name == std::string(23, 'x') + "\x82\xa0");
}

static void TestDialogs(Menu& menu) {
    InputCounters& held = g_MenuController->held;
    menu.ShowConfirmation("Save?", false);
    assert(g_DialogCursor.index == 1 && g_DialogBox->visible);
    assert(g_YesIdle->visible && g_NoSelected->visible && !g_NoIdle->visible);
    held.horizontal = 1;
    held.buttons[0] = 1;
    assert(menu.UpdateConfirmation() == kDialogWaiting);
    assert(g_DialogCursor.index == 0 && last_cue == kMenuMove);
    assert(g_YesSelected->visible && g_NoIdle->visible && !g_YesIdle->visible);
    held.horizontal = 0;
    assert(menu.UpdateConfirmation() == kDialogYes && last_cue == kMenuConfirm);
    assert(!g_DialogBox->visible && !g_YesSelected->visible && !g_YesIdle->visible);
    assert(!g_NoSelected->visible && !g_NoIdle->visible);
    menu.ShowConfirmation("Continue?", false);
    assert(menu.UpdateConfirmation() == kDialogNo);
    held.buttons[0] = 0;
    menu.ShowConfirmation("Exit?", true);
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(menu.UpdateConfirmation() == kDialogCanceled && last_cue == kMenuCancel);
    SetKeyHeld(DIK_ESCAPE, 0);
    menu.ShowMessage("Ready");
    assert(menu.UpdateMessage() == kDialogWaiting && g_DialogBox->visible);
    held.buttons[0] = 1;
    assert(menu.UpdateMessage() == kDialogAccepted && !g_DialogBox->visible);
    g_MenuController->Clear();
}

static void TestProfileSelection(Menu& menu) {
    for (int i = 0; i < 16; ++i) {
        g_ProfileList.names.push_back("first.pf");
    }
    g_ProfileList.names.push_back("last.pf");
    InputCounters& held = g_MenuController->held;
    MenuCursor cursor = { 17, 16, &held.vertical, 0, 0 };
    g_ProfileCursor = cursor;

    std::string file_name, display_name;
    held.horizontal = 1;
    held.vertical = 1;
    held.buttons[0] = 1;
    assert(menu.UpdateProfileList(file_name, display_name) == kDialogAccepted);
    assert(g_ProfileCursor.index == 16 && file_name == "last.pf" && display_name == "last");
    assert(last_cue == kMenuConfirm);

    held.horizontal = -1;
    held.buttons[0] = 0;
    assert(menu.UpdateProfileList(file_name, display_name) == kDialogWaiting);
    assert(g_ProfileCursor.index == 0 && last_cue == kMenuMove);
    held.horizontal = 0;
    held.buttons[1] = 1;
    assert(menu.UpdateProfileList(file_name, display_name) == kDialogCanceled);
    assert(g_ProfileCursor.index == 1 && last_cue == kMenuCancel);
    assert(file_name == "last.pf" && display_name == "last");
    g_MenuController->Clear();
}

static void TestKeyCapture(PlayerProfile& profile) {
    g_MenuInput.active_device = kKeyboardDevice;
    CProfileKeyConfig menu(&profile, 0);
    assert(name_height == 9 && profile.name_sprite.height == 32);
    assert(!menu.slot && menu.held == 1);
    assert(menu.guides[0].visible && !menu.guides[1].visible);

    unsigned char* keys = g_DirectInput.keyboard_state.keys;
    keys[DIK_A] = 0x80;
    assert(menu.Update() && menu.slot == 0);
    keys[DIK_A] = 0;
    keys[DIK_KANJI] = 0x80;
    assert(menu.Update() && menu.held == 0);
    keys[DIK_KANJI] = 0;
    keys[DIK_A] = keys[DIK_B] = 0x80;
    assert(menu.Update() && menu.slot == 2);
    assert(menu.bindings.keys[0] == DIK_A && menu.bindings.keys[1] == DIK_B);
    assert(menu.Update() && menu.slot == 2);
    keys[DIK_A] = keys[DIK_B] = 0;
    assert(menu.Update());
    keys[DIK_A] = 0x80;
    assert(menu.Update() && menu.slot == 2);
    keys[DIK_A] = 0;
    for (int i = 0; i < 20; ++i) {
        assert(menu.Update());
    }
    assert(menu.guides[0].alpha == 255);
    menu.guides[0].visible = false;
    menu.guides[0].Update();
    assert(menu.guides[0].sprite.vertices[0].color == 0xf0ffffff);

    // An axis selects the pad immediately. Button capture waits for a neutral stick.
    DIJOYSTATE& pad = g_DirectInput.pad_states[0];
    pad.lX = -501;
    pad.rgbButtons[1] = 0x80;
    assert(menu.Update() && menu.slot == 4 && menu.bindings.device == 0);
    assert(menu.bindings.keys[0] == DIK_A && menu.bindings.keys[4] == -1);
    pad.lX = -500;
    pad.rgbButtons[1] = 0;
    assert(menu.Update() && menu.held == 0);
    pad.rgbButtons[0] = pad.rgbButtons[1] = 0x80;
    assert(menu.Update() && menu.slot == CProfileKeyConfig::kSlotCount);
    assert(menu.bindings.keys[4] == 0 && menu.bindings.keys[5] == 1);
    assert(menu.bindings.keys[6] == -1 && menu.bindings.keys[11] == 0);
    memset(&pad, 0, sizeof(pad));

    g_MenuController->held.horizontal = 1;
    assert(menu.Update() && menu.control_option == 1 && last_cue == kMenuMove);
    assert(menu.choices[0]->sprite.vertices[0].color == 0xff808080);
    g_MenuController->held.horizontal = 0;
    g_MenuController->held.buttons[0] = 1;
    g_MenuInput.active_device = 0;
    assert(!menu.Update() && saved == 1 && profile.controller.control_option == 1);
    assert(profile.selected_device == 0 && profile.input.bindings.keys[5] == 1);
    assert(PlayerInput(0) == &g_Gamepads[0] && last_cue == kMenuConfirm);
    ReleaseDevice(0);
    g_MenuController->Clear();
    TestDialogs(menu);
    TestProfileSelection(menu);
}

static void TestCancel(PlayerProfile& profile) {
    g_MenuInput.active_device = kKeyboardDevice;
    CProfileKeyConfig menu(&profile, 1);
    assert(menu.Capture());
    DIJOYSTATE& pad = g_DirectInput.pad_states[0];
    pad.rgbButtons[0] = 0x80;
    assert(menu.Capture() && menu.slot == 4 && menu.bindings.keys[4] == -1);
    pad.rgbButtons[0] = 0;
    assert(menu.Capture());
    pad.rgbButtons[0] = 0x80;
    assert(menu.Capture() && menu.slot == 5 && menu.bindings.keys[4] == 0);
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(!menu.Update() && last_cue == kMenuCancel && saved == 1);
    assert(!PlayerInput(1));
    SetKeyHeld(DIK_ESCAPE, 0);
}

static int DrawsForTexture(TextureHandle texture) {
    int matches = 0;
    for (int i = 0; i < g_Log.draw_count; ++i) {
        if (g_Log.draws[i].texture == texture) {
            ++matches;
        }
    }
    return matches;
}

static const DrawCall& FindDraw(TextureHandle texture) {
    for (int i = 0; i < g_Log.draw_count; ++i) {
        if (g_Log.draws[i].texture == texture) {
            return g_Log.draws[i];
        }
    }
    assert(false);
    return g_Log.draws[0];
}

#include "deck_checks.h"
#include "tile_draw_checks.h"
#include "reward_checks.h"
#include "profile_select_checks.h"
#include "replay_menu_checks.h"
#include "result_checks.h"
#include "menu_practice_checks.h"
#include "story_results_checks.h"
#include "title_checks.h"
#include "menu_music_checks.h"
#include "menu_connect_checks.h"
#include "opening_checks.h"
#include "scenario_checks.h"
#include "versus_checks.h"
#include "network_select_checks.h"
#include "profile_menu_checks.h"
#include "menu_config_checks.h"

int main() {
    static IDirect3DTexture9Vtbl methods;
    methods.Release = ReleaseTexture;
    g_TestTexture.lpVtbl = &methods;
    TestMenuSetup();
    g_Gamepads.resize(1);
    g_DirectInput.pad_count = 1;
    g_DirectInput.pad_states.push_back(DIJOYSTATE());
    g_DirectInput.button_counts.push_back(2);
    PlayerProfile& profile = *Profile(0);
    TestDefaults(profile);
    TestKeyCapture(profile);
    TestCancel(profile);
    TestStageUnlocks();
    TestStoryCardStats();
    TestRewardCards();
    TestSelectMenu();
    TestReplayMenu();
    TestContinue();
    TestResults();
    TestBattleMenu();
    TestProfileMenu();
    TestConfigMenu();
    TestPracticeMenu();
    TestStoryResults();
    TestTitle();
    TestMusicMenu();
    TestConnectMenu();
    TestOpening();
    TestStoryClears();
    TestScenarioSelect();
    TestVersusSelect();
    TestNetworkSelection<CSelectSV>(kHostMode, kSceneSelectSV, kSceneLoadingSV);
    TestNetworkSelection<CSelectCL>(kClientMode, kSceneSelectCL, kSceneLoadingCL);
    Profile(1)->ReleaseNameTexture();
    profile.ReleaseNameTexture();
    profile.ReleaseNameTexture();
    ShutdownMenus();
    assert(g_ProfileList.Count() == 0);
    assert(released_textures == next_texture);
    assert(g_TextureManager.handles.free_slots.size() == next_texture);
    for (unsigned i = 1; i <= next_texture; ++i) {
        assert(!textures[i].live);
    }
    return 0;
}
