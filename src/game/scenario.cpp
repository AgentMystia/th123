#include "game/scenario.h"
#include "game/character_manager.h"
#include "game/scenario_commands.h"
#include "core/character_name.h"

CScenarioData::~CScenarioData() {
    script.Clear();
    window.Release();
}

void CScenarioData::SetTextColor(unsigned char red, unsigned char green, unsigned char blue) {
    FontStyle& colors = style;
    colors.red_top = 255;
    colors.green_top = 255;
    colors.blue_top = 255;
    colors.red_bottom = red;
    colors.green_bottom = green;
    colors.blue_bottom = blue;
    font.SetStyle(colors);
}

void CScenarioData::Initialize(CInputManagerCluster* cluster) {
    input = cluster;
    window_color = 0x80000000;
    SetTextColor(200, 200, 200);
    results.Reset();
}

void CScenarioData::Start() {
    while (!Update()) {
    }
}

// Seeking by command index preserves the checked deque offset operation in VC8.
static inline void SeekCommand(CScript& script, int index) {
    script.cursor = script.commands.begin() + index;
}

bool CScenarioData::SeekLabel(std::string name) {
    // Next leaves the cursor just after the first matching label, or at end.
    CScript& reader = script;
    SeekCommand(reader, 0);
    for (;;) {
        CCommandBase* command = reader.Next();
        if (!command)
            return false;
        if (command->id == ScenarioCommands::kLabel &&
                static_cast<ScenarioCommands::Text*>(command)->arg1 == name)
            break;
    }
    return true;
}

void CScenarioData::Reset() {
    portraits.clear();
    effects.ReleaseAll();
}

void CScenarioData::Load(const char* path) {
    portraits.clear();
    ResetState();
    results.Hide();
    script.Load(path, 0);
}

void CScenarioData::ResetState() {
    for (Portraits::iterator it = portraits.begin(); it != portraits.end(); ++it) {
        ScenarioPortrait& portrait = it->second;
        portrait.slide = 30;
        portrait.distance = 400;
        portrait.offset_y = 0;
        portrait.inactive_offset = 0;
        portrait.visible = false;
        portrait.showing = false;
        portrait.speaking = false;
        portrait.waiting_for_action = false;
    }
    paused = false;
    show_window = false;
    ending = false;
    unknown_842 = false;
    new_page = false;
    auto_advance = false;
    window.Reset();
    balloon_tail = 0;
    signal = 0;
    text = "";
    text_color = "";
    speaker = "";
    text_x = 8;
    text_y = 392;
    text_width = 624;
    window_height = 0;
    delay = 0;
    pause_frames = 0;
    text_fade_step = 20;
    backgrounds.clear();
    overlays.clear();
    text_layers.clear();
    effects.ReleaseAll();
    g_CharacterManager->Release(3);
}

ScenarioPortrait::ScenarioPortrait() {
    slide = 30;
    distance = 400;
    offset_y = 0;
    inactive_offset = 0;
    visible = false;
    showing = false;
    speaking = false;
    waiting_for_action = false;
    texture = 0;
}

void CScenarioData::AddCharacter(std::string key, std::string name, int slot, int x, int y,
                                 unsigned char red, unsigned char green, unsigned char blue) {
    ScenarioPortrait portrait;
    portrait.name = name;
    portrait.side = static_cast<signed char>(slot);
    if (portrait.side > 0) {
        portrait.direction = -1;
        portrait.sprite.SetScale(-1, 1);
        portrait.x = 640 - x;
    } else {
        portrait.x = x;
        portrait.direction = 1;
    }
    portrait.y = y + 480;
    portrait.red = red;
    portrait.green = green;
    portrait.blue = blue;
    // Duplicate keys keep the existing portrait. The current command still
    // changes the text color and may request an extra actor.
    portraits.insert(std::pair<std::string, ScenarioPortrait>(key, portrait));
    SetTextColor(portrait.red, portrait.green, portrait.blue);
    if (slot >= 3) {
        // The asynchronous request borrows guest until the loader is done.
        guest.character = FindCharacterId(name);
        guest.palette = 0;
        guest.deck_slot = 0;
        guest.player_index = static_cast<char>(slot);
        guest.controller = 0;
        g_CharacterManager->Load(3, &guest, true);
    }
}
