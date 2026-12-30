#pragma once

#include "framework/application.h"
#include "battle/effect_sprite.h"
#include "battle/effect_manager.h"
#include "graphics/tile.h"
#include "graphics/design.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "core/character_id.h"
#include "input/opening_script.h"

struct MatchSetup;

enum SceneId {
    kSceneLogo = 0,
    kSceneOpening = 1,
    kSceneTitle = 2,
    kSceneSelect = 3,
    kSceneBattle = 5,
    kSceneLoading = 6,
    kSceneSelectSV = 8,
    kSceneSelectCL = 9,
    kSceneLoadingSV = 10,
    kSceneLoadingCL = 11,
    kSceneLoadingWatch = 12,
    kSceneBattleSV = 13,
    kSceneBattleCL = 14,
    kSceneBattleWatch = 15,
    kSceneSelectScenario = 16,
    kSceneEnding = 20
};

// Scenes using the application fade capture its pointer on construction.
class CSceneBase : public IScene {
public:
    CSceneBase() : fade(g_Application.fade) {}
    IFade* fade;
};

TH123_SIZE(CSceneBase, 8);

// The factory supplies allocation sizes even for scenes whose data is still opaque.
class CLogo : public IScene {
public:
    CLogo();
    virtual ~CLogo();
    virtual int Update();
    virtual bool Draw();

    TextureHandle texture;
    CEffectSprite logo;
    CTile tile;
    int frame;
};

TH123_SIZE(CLogo, 0x198);
TH123_OFFSET(CLogo, logo, 0x08);
TH123_OFFSET(CLogo, tile, 0xf0);
TH123_OFFSET(CLogo, frame, 0x194);

class Opening : public CSceneBase {
public:
    Opening();
    virtual ~Opening();
    virtual int Update();
    virtual bool Draw();

    OpeningScript opening;
    int unknown_98;
    bool unknown_9c;
};

TH123_SIZE(Opening, 0xa0);
TH123_OFFSET(Opening, opening, 0x08);
TH123_OFFSET(Opening, unknown_9c, 0x9c);

class CLoading : public IScene {
public:
    CLoading();
    virtual ~CLoading();
    virtual int Update();
    virtual bool Draw();

    TextureHandle backdrop_texture;
    CSprite backdrop;
    TextureHandle gear_texture;
    CSprite gear;
    int frame;
};

TH123_SIZE(CLoading, 0x138);
TH123_OFFSET(CLoading, backdrop, 0x08);
TH123_OFFSET(CLoading, gear, 0xa0);
TH123_OFFSET(CLoading, frame, 0x134);

class CTitle : public CSceneBase {
public:
    enum Command {
        kStory, kArcade, kVersusComputer, kVersusPlayer, kConnect, kPractice,
        kReplay, kMusic, kResults, kProfile, kConfig, kExit, kCommandCount
    };
    enum State { kOpening, kPrompt, kCommands };
    enum { kLayerCount = 5, kSlideFrames = 16 };

    CTitle();
    virtual ~CTitle();
    virtual int Update();
    virtual bool Draw();
    virtual void Enter(int previous_id);
    virtual void Leave(int next_id);

    OpeningScript opening;
    TextureHandle layer_textures[kLayerCount];
    CSprite layers[kLayerCount];
    TextureHandle gear_texture;
    CSprite gear;
    TextureHandle label_textures[2];
    CSprite unknown_430;
    CTile labels;
    CTile selected_label;
    float row_height;
    MenuCursor cursor;
    CDesignBase design;
    CDesignObjectBase* headings[2];
    CDesignObjectBase* panel;
    CDesignObjectBase* layer_anchors[kLayerCount];
    CDesignObjectBase* label_anchor;
    CDesignObjectBase* gear_anchor;
    CDesignSprite* highlight;
    int frame;
    State state;
    int slide;
    bool after_ending;
    int ending_frame;

private:
    void Animate();
};

TH123_SIZE(CTitle, 0x698);
TH123_OFFSET(CTitle, layers, 0xac);
TH123_OFFSET(CTitle, gear, 0x394);
TH123_OFFSET(CTitle, labels, 0x4c4);
TH123_OFFSET(CTitle, cursor, 0x610);
TH123_OFFSET(CTitle, design, 0x624);
TH123_OFFSET(CTitle, layer_anchors, 0x664);
TH123_OFFSET(CTitle, highlight, 0x680);
TH123_OFFSET(CTitle, frame, 0x684);
TH123_OFFSET(CTitle, ending_frame, 0x694);

class CSelect : public CSceneBase {
public:
    enum State { kCharacters, kStages };
    enum PlayerState { kChoosingCharacter, kChoosingDeck, kChoosingDirection, kReady };
    enum { kRandom = kPlayableCharacters, kPortraitSlots = kPlayableCharacters + 1,
           kStageSlots = 21, kTrackSlots = 30, kDeckSlots = 4, kPaletteCount = 8 };

    CSelect();
    virtual ~CSelect();
    virtual int Update();
    virtual bool Draw();
    virtual void Enter(int previous_id);
    virtual void Leave(int next_id);
    virtual int UpdateSelection();

    int state; // State
    MatchSetup* setup;
    CInputManager* inputs[2];
    CInputManagerCluster shared_input;
    bool enabled[2];
    bool allow_join;
    int character_count;
    std::vector<CharacterId> characters;
    int stage_count, track_count;
    std::vector<int> stages;
    std::vector<int> tracks;
    // Original row numbers survive filtering by the unlocked stages.
    std::vector<int> track_slots;
    std::vector<int> alternate_tracks;
    std::string unknown_f0[2];
    MenuCursor character_cursors[2];
    MenuGrid options[2]; // Horizontal deck choice, vertical palette choice.
    CDesignBase character_design;
    TextureHandle unknown_1d4[2];
    CSprite unknown_1dc[2];
    TextureHandle background_texture;
    CSprite background;
    TextureHandle deck_texture;
    CTile deck_icons;
    TextureHandle name_textures[kPortraitSlots];
    CSprite names[kPortraitSlots];
    TextureHandle icon_textures[kPlayableCharacters];
    CSprite icons[kPlayableCharacters];
    TextureHandle portrait_textures[2];
    CSprite portraits[2];
    int slide_frames[2];
    int portrait_frames[2];
    int stand_frames[2];
    int deck_frames[2];
    int roulette_frames[2];
    CDesignSprite* strips[2];
    CDesignSprite* profile_frames[2];
    CDesignSprite* deck_horizontal[2];
    CDesignSprite* deck_vertical[2];
    unsigned char unknown_1e14[4];
    CDesignSprite* title;
    CDesignObjectBase* icon_anchor;
    CDesignObjectBase* portrait_anchors[2];
    CDesignObjectBase* name_anchors[2];
    CDesignObjectBase* stand_anchors[2];
    CDesignObjectBase* deck_anchors[2];
    CDesignSprite* profile_anchors[2];
    float icon_spacing;
    float icon_offset;
    CDesignObjectBase* circle_anchors[2];
    TextureHandle circle_textures[2];
    CSprite circles[2];
    float circle_angles[2];
    CDesignObjectBase* wheel_anchors[2];
    CDesignSprite* selection_markers[2];
    TextureHandle wheel_textures[2];
    CSprite wheels[2];
    TextureHandle unknown_20d0;
    CSprite* profile_names[2];
    CDesignSprite* panel_anchor;
    TextureHandle panel_textures[2];
    CSpriteEx panels[2];
    int frame;
    int intro_frames;
    char ready[2]; // PlayerState
    bool random_deck[2];
    bool unknown_22c4[2];
    unsigned char unknown_22c6[2];
    EffectObjectBase* stands[2];
    CEffectManager<CSelectObject> effects[2];
    CDesignBase background_design;
    MenuCursor stage_cursor;
    MenuCursor track_cursor;
    CDesignBase stage_design;
    TextureHandle track_textures[kTrackSlots];
    CSprite track_names[kTrackSlots];
    TextureHandle preview_textures[kStageSlots];
    TextureHandle stage_textures[kStageSlots];
    CSprite previews[kStageSlots];
    CSprite stage_names[kStageSlots];
    CDesignSprite* labels[3];
    CDesignObjectBase* preview_anchor;
    CDesignObjectBase* stage_anchor;
    CDesignObjectBase* track_anchor;
    int opacity; // Negative during the delay before stage confirmation.
    int stage_slide_frames;
    float slide_offset;
    float slide_start;
    MenuGuide guides[2];

    void ResolveRandomChoices();

private:
    void RefreshPortrait(int player, int character);
    void RefreshStand(int player, int character, int palette, bool restart);
    int UpdateCharacters();
    int UpdateStages();
    void DrawCharacters();
    void DrawStages();
};

TH123_SIZE(CSelect, 0x50c0);
TH123_OFFSET(CSelect, shared_input, 0x18);
TH123_OFFSET(CSelect, characters, 0x98);
TH123_OFFSET(CSelect, stages, 0xb0);
TH123_OFFSET(CSelect, track_slots, 0xd0);
TH123_OFFSET(CSelect, character_cursors, 0x128);
TH123_OFFSET(CSelect, options, 0x150);
TH123_OFFSET(CSelect, character_design, 0x1a0);
TH123_OFFSET(CSelect, deck_icons, 0x3a0);
TH123_OFFSET(CSelect, portraits, 0x1ca4);
TH123_OFFSET(CSelect, strips, 0x1df4);
TH123_OFFSET(CSelect, profile_anchors, 0x1e40);
TH123_OFFSET(CSelect, circle_angles, 0x1f88);
TH123_OFFSET(CSelect, selection_markers, 0x1f98);
TH123_OFFSET(CSelect, profile_names, 0x20d4);
TH123_OFFSET(CSelect, panels, 0x20e8);
TH123_OFFSET(CSelect, ready, 0x22c0);
TH123_OFFSET(CSelect, effects, 0x22d0);
TH123_OFFSET(CSelect, stage_cursor, 0x242c);
TH123_OFFSET(CSelect, stage_design, 0x2454);
TH123_OFFSET(CSelect, previews, 0x3700);
TH123_OFFSET(CSelect, preview_anchor, 0x4f54);
TH123_OFFSET(CSelect, opacity, 0x4f60);
TH123_OFFSET(CSelect, guides, 0x4f70);

class CSelectScenario : public CSceneBase {
public:
    enum State { kCharacter, kOptions };
    enum { kDifficultyCount = 4, kDeckCount = 4 };

    CSelectScenario();
    virtual ~CSelectScenario();
    virtual int Update();
    virtual bool Draw();
    virtual void Enter(int previous_id);
    virtual void Leave(int next_id);
    virtual int UpdateSelection();

    MatchSetup* setup;
    CInputManager* input;
    std::string unknown_10;
    std::vector<CharacterId> characters;
    int count;
    TextureHandle background_texture;
    CSprite background;
    TextureHandle clear_texture;
    CSprite clear_mark;
    TextureHandle name_textures[kPlayableCharacters];
    CSprite names[kPlayableCharacters];
    TextureHandle portrait_texture;
    CSprite portrait;
    CDesignObjectBase* name_anchor;
    CDesignObjectBase* mode_label;
    CDesignSprite* profile_anchor;
    CSprite* profile_name;
    TextureHandle option_textures[2];
    CSprite options[2];
    TextureHandle difficulty_textures[kDifficultyCount];
    CSprite difficulties[kDifficultyCount];
    TextureHandle deck_texture;
    CTile deck_icons;
    MenuCursor character_cursor;
    MenuCursor row_cursor;
    MenuCursor difficulty_cursor;
    MenuCursor deck_cursor;
    CDesignBase design;
    CDesignSprite* labels[3];
    unsigned char unknown_12c0[8];
    int slide_frames;
    float slide_offset;
    float slide_start;
    MenuGuide guides[2];
    State state;

private:
    void RefreshPortrait(int id);
};

TH123_SIZE(CSelectScenario, 0x1428);
TH123_OFFSET(CSelectScenario, characters, 0x2c);
TH123_OFFSET(CSelectScenario, names, 0x1c0);
TH123_OFFSET(CSelectScenario, portrait, 0xd54);
TH123_OFFSET(CSelectScenario, profile_name, 0xdf4);
TH123_OFFSET(CSelectScenario, difficulties, 0xf38);
TH123_OFFSET(CSelectScenario, deck_icons, 0x118c);
TH123_OFFSET(CSelectScenario, character_cursor, 0x1230);
TH123_OFFSET(CSelectScenario, design, 0x1280);
TH123_OFFSET(CSelectScenario, guides, 0x12d4);
TH123_OFFSET(CSelectScenario, state, 0x1424);

class CBattle : public IScene {
public:
    CBattle();
    virtual ~CBattle();
    virtual int Update();
    virtual bool Draw();
    virtual void Leave(int next_id);

    bool skip_frame;
};

TH123_SIZE(CBattle, 8);
TH123_OFFSET(CBattle, skip_frame, 4);

class Ending : public IScene {
public:
    Ending();
    virtual ~Ending();
    virtual int Update();
    virtual bool Draw();

    virtual void Enter(int previous_id);
    virtual void Leave(int next_id);

    OpeningScript credits;
    bool rolling;
    bool playing;
    bool fading;
    unsigned char opacity;
};

TH123_SIZE(Ending, 0x98);
TH123_OFFSET(Ending, credits, 0x04);
TH123_OFFSET(Ending, rolling, 0x94);
TH123_OFFSET(Ending, opacity, 0x97);

class CSelectSV : public CSelect {
public:
    CSelectSV();
    virtual int Update();
    virtual void Enter(int previous_id);

    bool submitted;
};

TH123_SIZE(CSelectSV, 0x50c4);
TH123_OFFSET(CSelectSV, submitted, 0x50c0);

class CLoadingSV : public CLoading {
public:
    CLoadingSV();
    virtual int Update();
};

TH123_SIZE(CLoadingSV, 0x138);

class CBattleSV : public CBattle {
public:
    CBattleSV();
    virtual int Update();
    virtual void Enter(int previous_id);

    CInputManagerEx* local_input;
};

TH123_SIZE(CBattleSV, 0xc);
TH123_OFFSET(CBattleSV, local_input, 0x08);

class CSelectCL : public CSelect {
public:
    CSelectCL();
    virtual int Update();
    virtual void Enter(int previous_id);

    bool submitted;
};

TH123_SIZE(CSelectCL, 0x50c4);
TH123_OFFSET(CSelectCL, submitted, 0x50c0);

class CLoadingCL : public CLoading {
public:
    CLoadingCL();
    virtual int Update();
};

TH123_SIZE(CLoadingCL, 0x138);

class CBattleCL : public CBattle {
public:
    CBattleCL();
    virtual int Update();
    virtual void Enter(int previous_id);

    CInputManagerEx* local_input;
};

TH123_SIZE(CBattleCL, 0xc);
TH123_OFFSET(CBattleCL, local_input, 0x08);

class CLoadingWatch : public IScene {
public:
    CLoadingWatch();
    virtual ~CLoadingWatch();
    virtual int Update();
    virtual bool Draw();
    virtual void Enter(int previous_id);

    TextureHandle backdrop_texture;
    CSprite backdrop;
    TextureHandle gear_texture;
    CSprite gear;
    MenuGuide guide;
    int frame;
    enum State { kWaiting, kLoading } state;
};

TH123_SIZE(CLoadingWatch, 0x1e4);
TH123_OFFSET(CLoadingWatch, backdrop, 0x08);
TH123_OFFSET(CLoadingWatch, gear, 0xa0);
TH123_OFFSET(CLoadingWatch, guide, 0x134);
TH123_OFFSET(CLoadingWatch, frame, 0x1dc);
TH123_OFFSET(CLoadingWatch, state, 0x1e0);

class CBattleWatch : public CBattle {
public:
    CBattleWatch();
    virtual int Update();
    virtual void Enter(int previous_id);
    virtual void Leave(int next_id);
};

TH123_SIZE(CBattleWatch, 0x8);
