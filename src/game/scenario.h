#pragma once

#include "battle/environment.h"
#include "battle/player_info.h"
#include "battle/system_effect.h"
#include "game/dialogue.h"
#include "game/scenario_results.h"
#include "input/font.h"
#include "script/script.h"

#include <string>

class CInputManagerCluster;

// Versus results stop on zero or a negative status. The ending scene
// checks only for zero, so the return type cannot be reduced to bool.
class CScenarioData : public Environment {
public:
    CScenarioData();
    ~CScenarioData();
    virtual void Initialize(CInputManagerCluster* input);
    virtual void Reset();
    virtual signed char Update();
    virtual void Draw();

    void Load(const char* path);
    void Start();
    bool SeekLabel(std::string name);

    void AddCharacter(std::string key, std::string name, int slot, int x, int y,
                      unsigned char red, unsigned char green, unsigned char blue);
    void ResetState();
    void SetTextColor(unsigned char red, unsigned char green, unsigned char blue);

    typedef std::map<std::string, ScenarioPortrait> Portraits;
    typedef std::list<ScenarioImage> Images;

    void AdvanceImages(Images& images);
    void FadeText();
    void SetText(const std::string& message);

    SystemEffects effects;
    CInputManagerCluster* input;
    CFont font;
    FontStyle style;
    int unknown_324;
    float text_x;
    float text_y;
    int text_width;
    int window_height;
    unsigned long window_color;
    Portraits portraits;
    Images backgrounds;
    Images overlays;
    Images text_layers;
    CScript script;
    ScenarioResults results;
    DialogueWindow window;
    int balloon_tail;
    float balloon_x;
    float balloon_y;
    std::string text;
    std::string text_color;
    std::string speaker;
    int speaker_slot;
    bool paused;
    bool show_window;
    bool unknown_842;
    bool ending;
    bool new_page;
    bool auto_advance;
    int signal;
    int delay;
    int pause_frames;
    int text_fade_step;
    PlayerInfo guest;
};

TH123_SIZE(CScenarioData, 0x878);
TH123_OFFSET(CScenarioData, effects, 0x04);
TH123_OFFSET(CScenarioData, input, 0x64);
TH123_OFFSET(CScenarioData, font, 0x68);
TH123_OFFSET(CScenarioData, style, 0x1fc);
TH123_OFFSET(CScenarioData, portraits, 0x33c);
TH123_OFFSET(CScenarioData, script, 0x36c);
TH123_OFFSET(CScenarioData, results, 0x3a0);
TH123_OFFSET(CScenarioData, window, 0x4c8);
TH123_OFFSET(CScenarioData, text, 0x7e8);
TH123_OFFSET(CScenarioData, paused, 0x840);
TH123_OFFSET(CScenarioData, signal, 0x848);
TH123_OFFSET(CScenarioData, guest, 0x858);
