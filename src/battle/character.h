#pragma once

#include "battle/attack_object.h"
#include "battle/cut_in.h"
#include "battle/cards.h"
#include "battle/character_object_manager.h"
#include "battle/sprite_trail.h"
#include "input/input_manager.h"

#include <deque>

struct PlayerInfo;

// Characters keep four attack or movement buttons followed by two paired actions.
// Menu-only inputs stay on the device.
struct CharacterInput {
    int horizontal;
    int vertical;
    unsigned int buttons[6];
};

TH123_SIZE(CharacterInput, 0x20);

class Character : public AttackObject {
protected:
    Character();

public:
    enum Action {
        kIdle,
        kStartCrouch,
        kCrouching,
        kStandUp,
        kWalkForward,
        kWalkBack,
        kJump,
        kJumpForward,
        kJumpBack,
        kFalling,
        kLand = 10,
        kFirstHit = 50,
        kFirstDown = 95,
        kLastDown = 99,
        kLastHit = 149,
        kFirstGuard = 150,
        kLastGroundGuard = 157,
        kAirGuardAction = 158,
        kGuardEnd = 168,
        kRecoverForward = 180,
        kRecoverBack = 181,
        kFirstWakeup = 197,
        kLastWakeup = 199,
        kFirstAttack = 200,
        kDashForward = 200,
        kDashBack = 201,
        kAirDashForward = 202,
        kAirDashBack = 203,
        kDashStop = 204,
        kJumpCancel = 208,
        kJumpCancelForward = 209,
        kJumpCancelBack = 210,
        kFlight = 214,
        kEscapeDown = 220,
        kEscapeDownBack = 222,
        kEscapeForward = 223,
        kEscapeBack = 224,
        kEscapeAirBack = 225,
        kEscapeAirForward = 226,
        kLastNormal = 299,
        kFirstSkill = 300,
        kLastSkill = 599,
        kStoryIdle = 700
    };

    enum MovementCommand {
        kDoubleRight = 1,
        kDoubleLeft = 2,
        kHighJump = 4,
        kHighJumpBack = 8,
        kHighJumpForward = 16,
        kDoubleD = 32
    };

    enum Weather {
        kFreeGuardEscape = 0,
        kShortenOnCardUse = 1,
        kCheaperCards = 2,
        kSkillChain = 3,
        kFastRecharge = 4,
        kGrazeStrikes = 5,
        kShortenOnCardLoss = 7,
        kFastRepair = 8,
        kExtraAirMove = 10,
        kEndOnCardUse = 11,
        kRandomWeather = 19,
        kNoWeather = 21
    };
    enum ControlMode { kStoryOpponent = 2, kPractice = 3 };
    enum {
        kFullHealth = 10000,
        kHandSize = 5,
        kCardSound = 36,
        kFirstSkillCard = 100,
        kLastSkillCard = 199,
        kFirstSpellCard = 200,
        kOrbCapacity = 200,
        kFullSpirit = kOrbCapacity * 5,
        kRepairTime = 4800,
        kSkillCount = 32,
        kMaxSkillLevel = 4,
        kCardCost = 500,
        kHistorySize = 90,
        kBufferTime = 10
    };

    enum GuardResult {
        kNoGuard,
        kStandGuard,
        kWrongStandGuard,
        kCrouchGuard,
        kWrongCrouchGuard,
        kAirGuard,
        kAutoGuard
    };

    enum { kSoundCount = 256 };

    explicit Character(PlayerInfo* setup);
    virtual ~Character() = 0;
    virtual void Transform();
    // Requires a live object manager. A story opponent also needs a valid
    // starting phase in its deck, including the associated card definition.
    virtual void ResetRound();
    virtual void GroundMovement();
    virtual bool HandleEvent(int id) = 0;
    virtual void HandleInput() = 0;
    virtual void DecodeCommands() = 0;
    virtual void CpuInput() = 0;
    virtual void StoryInput() = 0;

    void LoadResources();
    void LoadSounds();
    void ReplaceOpponent(Character* next);
    void RestoreSpirit();
    void StartTrail(int duration, char interval, unsigned long mask);

    // Time stop, movement and input are independent phases of the battle tick.
    void UpdateActions();
    void BeginFrame();
    void UpdateTimers();
    void DrawCard();
    void ShowStoryCard(int duration);
    bool NextStoryCard();
    // The caller supplies a nonnegative hand index.
    bool CanUseCard(char index);
    void RemoveTopCard();
    void SpendCardGauge(short amount);
    // The selected texture belongs to auxiliary_textures.
    void SetSpellBackground(char index, short duration);
    void CycleCard();
    void ReshuffleHand();
    // A zero cost selects the card's printed cost. Supply an index into the hand.
    // Only the selected card is recorded in used_cards, even for a multi-card cost.
    void UseCard(char index, char cost, int duration);
    void ResetInputBuffer();
    // Preserve the duration of a released button for one input update.
    void ReadInput();
    void PracticeInput();
    void UpdateInput();
    // Seed the full history with the current held state before the first UpdateInput.
    void ResetInputHistory();
    // Commands contain 1 to 20 keys in the range '0' through 'X'. The positive
    // window must fit in history. Returns zero on failure, or the first matching
    // button (1 to 4) for a trailing X. Ordinary matches return one.
    unsigned char MatchCommand(const char* command, char length, char window);
    // Takes the incoming attack flags. A CPU player may change its input here.
    GuardResult SelectGuard(unsigned int flags);
    bool InAirHitstun();
    void BreakOrbs(char count);
    void SpendSpirit(int amount, int delay);
    void UpdateSpirit();
    void AirRecovery();
    bool IsGrounded();
    void Move();
    void Stop();
    // If both fighters occupy the same X coordinate, keep the current facing.
    bool FaceOpponent();
    void RestoreHealth();
    void AddCardGauge(short amount);
    void UpdateSkills();
    bool IsBasicAction();
    bool IsHit();
    bool IsGuarding();
    bool IsWakingUp();
    bool IsDown();

    int character_id;
    char player_index;
    char palette;
    TextureHandle portrait_texture;
    CSprite portrait;
    SpellCutIn cut_in;
    short previous_hp;
    char preserve_speed;
    char air_moves;
    char air_dashes;
    char unknown_49d;
    short spirit;
    short max_spirit;
    short recharge_delay;
    short rebuild_progress;
    short pending_time_stop;
    short time_stop;
    short guard_lock;
    unsigned char struck_by_melee;
    unsigned char combo_flags;
    float combo_rate;
    short combo_hits;
    short combo_damage;
    short combo_limit;
    short recovery_delay;
    short stagger;
    short limit;
    short limit_delay;
    short story_immunity;
    bool airborne;
    char unknown_4c5;
    short graze_count;
    int skill_chain_count;
    char hand_reshuffled;
    char weather_healing;
    short weather_heal_bonus;
    float horizontal_scale;
    short target_distance;
    short unknown_4d6;
    char unknown_4d8;
    int unknown_4dc[8];
    int unknown_4fc[8];
    short strike_immunity;
    short throw_immunity;
    short projectile_immunity;
    short graze_time;
    short timer_524;
    short weather_immunity;
    short regen_time;
    char drain_weather;
    char unknown_52b;
    int weather;
    float attack_scale;
    float defense_scale;
    float stagger_scale;
    float limit_scale;
    float rate_scale;
    float spell_scale;
    float skill_scale;
    float card_gain_scale;
    float life_drain;
    float card_drain;
    float damage_reflection;
    float damage_accumulation_scale;
    short spirit_bonus;
    short unknown_562;
    Vec2 movement_scale;
    unsigned char can_graze_strikes;
    unsigned char break_wrong_guard;
    bool max_skills;
    unsigned char counter_on_first_hit;
    bool hide_cards;
    bool clamp_horizontal;
    bool clamp_vertical;
    char round_score; // Wins in versus mode, remaining lives in story mode.
    unsigned char knocked_out;
    // Copied before contact checks. The KO state also takes values 2 and 3.
    unsigned char knockout_snapshot;
    bool hold_down;
    bool round_ready;
    bool ignore_guard_direction;
    BattleDeck deck;
    short card_gauge;
    char cards;
    char max_cards;
    std::deque<HandCard> hand;
    std::deque<short> used_cards;
    CSprite card_sprite;
    char skill_levels[kSkillCount];
    char base_skill_levels[kSkillCount];
    int unknown_6e4;
    int unknown_6e8;
    int story_time; // Remaining ticks, -1 while untimed or inactive.
    int story_duration;
    char unknown_6f4;
    bool story_card_captured;
    ICharacterObjectManager* objects;
    std::deque<CharacterPatternData> pattern_data;
    int trail_time;
    SpriteTrail trail;
    char unknown_728;
    std::deque<TextureHandle> auxiliary_textures;
    short background_time;
    char background_index;
    float push_x;
    float unknown_748;
    float recoil_x;
    BattleController* input_device;
    CharacterInput input;
    CharacterInput buffered;
    unsigned int released[6];
    char buffer_time;
    // Oldest first. The low nibble encodes absolute directions (L, R, U, D).
    // The next six bits encode new presses (A, B, C, D, AB, BC).
    std::deque<unsigned short> history;
    unsigned int movement_commands;
    // Four bits per command, one for each possible final button.
    unsigned int skill_commands;
    char control_mode;
};

TH123_OFFSET(Character, player_index, 0x350);
TH123_OFFSET(Character, portrait, 0x358);
TH123_OFFSET(Character, cut_in, 0x3ec);
TH123_OFFSET(Character, preserve_speed, 0x49a);
TH123_OFFSET(Character, air_moves, 0x49b);
TH123_OFFSET(Character, spirit, 0x49e);
TH123_OFFSET(Character, time_stop, 0x4a8);
TH123_OFFSET(Character, struck_by_melee, 0x4ac);
TH123_OFFSET(Character, combo_rate, 0x4b0);
TH123_OFFSET(Character, stagger, 0x4bc);
TH123_OFFSET(Character, story_immunity, 0x4c2);
TH123_OFFSET(Character, airborne, 0x4c4);
TH123_OFFSET(Character, graze_count, 0x4c6);
TH123_OFFSET(Character, skill_chain_count, 0x4c8);
TH123_OFFSET(Character, hand_reshuffled, 0x4cc);
TH123_OFFSET(Character, weather_healing, 0x4cd);
TH123_OFFSET(Character, weather_heal_bonus, 0x4ce);
TH123_OFFSET(Character, horizontal_scale, 0x4d0);
TH123_OFFSET(Character, target_distance, 0x4d4);
TH123_OFFSET(Character, regen_time, 0x528);
TH123_OFFSET(Character, drain_weather, 0x52a);
TH123_OFFSET(Character, weather, 0x52c);
TH123_OFFSET(Character, attack_scale, 0x530);
TH123_OFFSET(Character, stagger_scale, 0x538);
TH123_OFFSET(Character, limit_scale, 0x53c);
TH123_OFFSET(Character, card_gain_scale, 0x54c);
TH123_OFFSET(Character, life_drain, 0x550);
TH123_OFFSET(Character, card_drain, 0x554);
TH123_OFFSET(Character, damage_reflection, 0x558);
TH123_OFFSET(Character, damage_accumulation_scale, 0x55c);
TH123_OFFSET(Character, movement_scale, 0x564);
TH123_OFFSET(Character, can_graze_strikes, 0x56c);
TH123_OFFSET(Character, break_wrong_guard, 0x56d);
TH123_OFFSET(Character, counter_on_first_hit, 0x56f);
TH123_OFFSET(Character, hide_cards, 0x570);
TH123_OFFSET(Character, round_score, 0x573);
TH123_OFFSET(Character, knocked_out, 0x574);
TH123_OFFSET(Character, knockout_snapshot, 0x575);
TH123_OFFSET(Character, round_ready, 0x577);
TH123_OFFSET(Character, ignore_guard_direction, 0x578);
TH123_OFFSET(Character, deck, 0x57c);
TH123_OFFSET(Character, card_gauge, 0x5e4);
TH123_OFFSET(Character, hand, 0x5e8);
TH123_OFFSET(Character, used_cards, 0x5fc);
TH123_OFFSET(Character, card_sprite, 0x610);
TH123_OFFSET(Character, skill_levels, 0x6a4);
TH123_OFFSET(Character, story_time, 0x6ec);
TH123_OFFSET(Character, story_duration, 0x6f0);
TH123_OFFSET(Character, story_card_captured, 0x6f5);
TH123_OFFSET(Character, objects, 0x6f8);
TH123_OFFSET(Character, pattern_data, 0x6fc);
TH123_OFFSET(Character, trail, 0x714);
TH123_OFFSET(Character, background_time, 0x740);
TH123_OFFSET(Character, background_index, 0x742);
TH123_OFFSET(Character, auxiliary_textures, 0x72c);
TH123_OFFSET(Character, input_device, 0x750);
TH123_OFFSET(Character, input, 0x754);
TH123_OFFSET(Character, buffered, 0x774);
TH123_OFFSET(Character, buffer_time, 0x7ac);
TH123_OFFSET(Character, history, 0x7b0);
TH123_OFFSET(Character, movement_commands, 0x7c4);
TH123_OFFSET(Character, control_mode, 0x7cc);

TH123_SIZE(Character, 0x7d0);

class CharacterEx : public Character {
protected:
    CharacterEx();

public:
    explicit CharacterEx(PlayerInfo* setup) : Character(setup) {}
    virtual ~CharacterEx() {}
    virtual void UpdateState();
    virtual void ResetRound();
    virtual bool HandleEvent(int id);
    virtual void DecodeCommands();
    virtual bool HandleCustomEvent(int id) = 0;

    // Fighter-specific action handlers fall back to these shared routines.
    void InitializeCommonAction();
    void UpdateCommonAction();

    CharacterObject* Spawn(short action, float x, float y, char direction, char layer,
                           const float* parameters, int count);
    void OverrideCameraX(bool enabled, float x);
    void OverrideCameraY(bool enabled, float y);
    void OverrideCameraScale(bool enabled, float value);

    void SetHorizontalSpeed(float speed_x);
    // Angles are relative to the facing direction. The upper limit comes first.
    void TrackOpponent(float maximum, float minimum);
    // Scale the reward and truncate toward zero. UpdateTimers handles a full gauge.
    void GainCardGauge(int amount);
    short ActionLock(short action);
    void AdvanceWeather();
    void ReduceSkillWeather();
    void SetTimeStop(short frames);
    // Card use can shorten the current weather even when it costs no spirit.
    void ReduceCardWeather();
    // The first card must be a skill in the fighter's layout.
    void UseFourColumnSkill();
    void UseFiveColumnSkill();
    // Pass the current pattern's move lock and the frame's jump-cancel flag.
    bool TryJumpCancel(int lock, int override_lock);
    bool TryDash(int lock, int override_lock);
    bool TryWallDash(int lock, int override_lock);
    bool TryAirDashForward(int lock, int override_lock, int limit, int first_sequence);
    bool TryAirDashBack(int lock, int override_lock, int limit, int first_sequence);
    bool TryFlight(int lock, int override_lock, int limit);
    // Requires a nonempty hand. Directional skill use starts action 690,
    // which handles payment separately.
    bool TrySystemCard(int lock);
    bool TryCycleCard();
    bool CanUseSkill();
    bool TryHighJump();
    bool TryGuardEscape();
    bool TryAirGuardEscape();
    void StartSpell(short id, int action_lock);
    void StartSkill(short id, int action_lock);
    void StartSkill(short id, short index, int action_lock);
    void TurnKeepingSpeed();
    // If the ground drops away, snap down small steps or begin a falling action.
    bool CheckLedge();
    // Several ground attacks query this before advancing the animation.
    bool CheckAttackTransition(bool variant);
    bool IsLanding();

    short action_data[5];
    float action_values[5];
    float aim_angle;
    // Set at startup for moves which can charge while a button stays held.
    char charging;
    char guard_effect_active;
    char unknown_7f6;
    char limit_shown;
    short card_gain_lock;
    float counter_tint_angle;
    // One flag per skill column, set outside skill-chain weather.
    char skill_used[5];
    float distance_phase;
    char weather_bounce;
    bool spawn_effect;
    bool guard_escape_locked;
    int effect_delay;
    int effect_time;
    short counters[6];
    short unknown_824[3];
    short return_to_idle;
    float unknown_82c[2];
    short speed_bonus;
    bool card_dash;
    float guard_push;
    bool guard_push_used;
    // Effects of system cards, updated independently of the current action.
    float armor_level;
    float power_level;
    float spirit_recovery_time;
    short grayscale_time;
    short yellow_tint_time;
    short rainbow_level;
    short rainbow_time;
    float story_walk_speed[2]; // Actions 705 and 706.
    Vec2 story_jump_speed;
    float story_jump_gravity;
    bool flag_868;
    short story_armor_icon;
    // Cleared together. Tenshi's story cue 139 writes the second halfword.
    short unknown_86c[8];
    short unknown_87c;
    short unknown_87e;
    bool skip_wakeup;
    short story_armor_state;
    short break_time;
    short break_duration;
    short story_countdown;
    short story_countdown_start;
    short center_x;
    short center_y;
};

TH123_SIZE(CharacterEx, 0x890);
TH123_OFFSET(CharacterEx, action_data, 0x7d0);
TH123_OFFSET(CharacterEx, aim_angle, 0x7f0);
TH123_OFFSET(CharacterEx, charging, 0x7f4);
TH123_OFFSET(CharacterEx, guard_effect_active, 0x7f5);
TH123_OFFSET(CharacterEx, limit_shown, 0x7f7);
TH123_OFFSET(CharacterEx, card_gain_lock, 0x7f8);
TH123_OFFSET(CharacterEx, counter_tint_angle, 0x7fc);
TH123_OFFSET(CharacterEx, skill_used, 0x800);
TH123_OFFSET(CharacterEx, distance_phase, 0x808);
TH123_OFFSET(CharacterEx, weather_bounce, 0x80c);
TH123_OFFSET(CharacterEx, guard_escape_locked, 0x80e);
TH123_OFFSET(CharacterEx, counters, 0x818);
TH123_OFFSET(CharacterEx, speed_bonus, 0x834);
TH123_OFFSET(CharacterEx, guard_push, 0x838);
TH123_OFFSET(CharacterEx, armor_level, 0x840);
TH123_OFFSET(CharacterEx, power_level, 0x844);
TH123_OFFSET(CharacterEx, spirit_recovery_time, 0x848);
TH123_OFFSET(CharacterEx, grayscale_time, 0x84c);
TH123_OFFSET(CharacterEx, yellow_tint_time, 0x84e);
TH123_OFFSET(CharacterEx, rainbow_level, 0x850);
TH123_OFFSET(CharacterEx, rainbow_time, 0x852);
TH123_OFFSET(CharacterEx, story_walk_speed, 0x854);
TH123_OFFSET(CharacterEx, story_jump_speed, 0x85c);
TH123_OFFSET(CharacterEx, story_jump_gravity, 0x864);
TH123_OFFSET(CharacterEx, unknown_86c, 0x86c);
TH123_OFFSET(CharacterEx, skip_wakeup, 0x880);
TH123_OFFSET(CharacterEx, story_armor_icon, 0x86a);
TH123_OFFSET(CharacterEx, story_armor_state, 0x882);
TH123_OFFSET(CharacterEx, break_time, 0x884);
TH123_OFFSET(CharacterEx, break_duration, 0x886);
TH123_OFFSET(CharacterEx, story_countdown, 0x888);
TH123_OFFSET(CharacterEx, story_countdown_start, 0x88a);
TH123_OFFSET(CharacterEx, center_x, 0x88c);

// These resources are copied into each fighter. Only the per-fighter additions
// to the texture vector are owned by the character.
extern std::vector<TextureHandle> g_CommonCharacterTextures;
extern std::map<int, CharacterPatternData*> g_CommonCharacterPatterns;
