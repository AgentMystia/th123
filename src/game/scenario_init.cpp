// VC8 emits the explicitly instantiated pair destructor in this subsection.
// Keep the two records at 00456a90 separate from the string at 00401e00.
#pragma code_seg(push, ".text$s")
#include <utility>
#pragma code_seg(pop)

#include "game/scenario.h"
#include "game/scenario_commands.h"

template std::pair<std::string, CScript::ICommandFactory*>::~pair();

static inline void SetGradient(FontStyle& initial) {
    initial.red_top = 255;
    initial.green_top = 255;
    initial.blue_top = 255;
    initial.red_bottom = 0;
    initial.green_bottom = 0;
    initial.blue_bottom = 0;
}

static inline void SetSpacing(FontStyle& initial) {
    initial.spacing = 0;
    initial.line_spacing = 8;
}

static inline void SetMargins(FontStyle& initial) {
    initial.margin_x = 0;
    initial.margin_y = 8;
}

CScenarioData::CScenarioData() : unknown_324(0) {
    using namespace ScenarioCommands;

    script.Register<Text>(kText, "");
    script.Register<Text>(kLabel, "Label");
    script.Register<CComCharacter>(kCharacter, "Character");
    script.Register<Face>(kFace, "Face");
    script.Register<PositionedObject>(kBalloon, "Balloon");
    script.Register<NamedAction>(kAction, "Action");
    script.Register<PositionedObject>(kObject, "Object");
    script.Register<Pair>(kStage, "Stage");
    script.Register<Text>(kPlayBgm, "Bgm");
    script.Register<Text>(kPlayBgm, "PlayBgm");
    script.Register<CCommand0>(kStopBgm, "StopBgm");
    script.Register<Pair>(kFadeBgm, "FadeBgm");
    script.Register<CrossFade>(kCrossFadeBgm, "CrossFadeBgm");
    script.Register<NamedAction>(kPlaySE, "PlaySE");
    script.Register<Text>(kBackground, "Background");
    script.Register<NamedValues>(kCG, "CG");
    script.Register<Number>(kSleep, "Sleep");
    script.Register<Number>(kNext, "Next");
    script.Register<NamedValues>(kFont, "Font");
    script.Register<Text>(kTextColor, "Color");
    script.Register<WindowColor>(kWindowColor, "WindowColor");
    script.Register<Pair>(kWindowPos, "WindowPos");
    script.Register<Number>(kHide, "Hide");
    script.Register<CCommand0>(kResult, "Result");
    script.Register<CCommand0>(kStaffRoll, "StaffRoll");
    script.Register<CCommand0>(kEnd, "End");

    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 24;
    SetGradient(style);
    SetMargins(style);
    SetSpacing(style);
    style.outline = true;
    font.SetStyle(style);
    window.Load();
}
