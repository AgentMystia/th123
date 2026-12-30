#define TH123_TEST_CHARACTER_STATE
#define TH123_TEST_REAL_HUD
#include "object_support.h"

#include "battle/player_info.h"
#include "core/character_name.h"
#include "effects/stage_weather.h"

#include <math.h>

int g_StageWeather;
unsigned int g_StageWeatherFrame;

namespace {

class RoundObjects : public ICharacterObjectManager {
public:
    RoundObjects() : clears(0) {}

    virtual CharacterObject* Create(CharacterObject*, Character*, short, float, float,
                                    char, char, const float*, int) { return 0; }
    virtual void ClearObjects() { ++clears; }
    virtual void BeginFrame() {}
    virtual void Update() {}
    virtual void Draw(char) {}
    virtual void DrawShadows() {}
    virtual void DrawCollision() {}
    virtual void ReplaceOpponent(Character*, Character*) {}
    virtual std::list<CharacterObject*>& Active() { return active; }

    int clears;
    std::list<CharacterObject*> active;
};

// Use the input and movement implementations, stopping at the request to start an
// action. The usual action handler would look up character-specific assets.
class Fighter : public CharacterEx {
public:
    Fighter() : action_changes(0), input_calls(0), cpu_calls(0), story_calls(0) {
        pattern = &sequence_data;
        pattern->action_lock = 0;
        attack_frame = &current_frame;
        player_index = 0;
        input_device = 0;
        input = CharacterInput();
        control_mode = 0;
        ignore_guard_direction = false;
        ResetInputBuffer();
        ResetInputHistory();
        movement_commands = skill_commands = 0;
        max_hp = 10000;
        RestoreHealth();
        previous_hp = hp;
        action = kIdle;
        direction = 1;
        position.x = 100;
        position.y = 0;
        Stop();
        air_moves = air_dashes = 0;
        pending_time_stop = time_stop = 0;
        recovery_delay = limit = limit_delay = 0;
        strike_immunity = throw_immunity = projectile_immunity = graze_time = 0;
        stagger = timer_524 = background_time = guard_lock = 0;
        weather_immunity = story_time = 0;
        cut_in.phase = SpellCutIn::kHidden;
        trail_time = 0;
        movement_scale.x = movement_scale.y = 1;
        push_x = recoil_x = 0;
        airborne = false;
        clamp_horizontal = clamp_vertical = true;
        spirit = max_spirit = kFullSpirit;
        recharge_delay = rebuild_progress = spirit_bonus = 0;
        weather = kNoWeather;
        max_skills = false;
        memset(base_skill_levels, 0, sizeof(base_skill_levels));
        card_gauge = cards = 0;
        max_cards = kHandSize;
    }

    explicit Fighter(PlayerInfo* setup)
        : CharacterEx(setup), action_changes(0), input_calls(0), cpu_calls(0), story_calls(0) {
        // Concrete fighters install their own object manager after constructing the base.
        objects = new RoundObjects;
    }

    virtual void Update() {}
    virtual void InitializeAction() {}
    virtual bool HandleCustomEvent(int) { return false; }
    virtual void HandleInput() { ++input_calls; }
    virtual void CpuInput() { ++cpu_calls; }
    virtual void StoryInput() { ++story_calls; }
    virtual void SetAction(short id) {
        ++action_changes;
        action = id;
    }

    virtual void SetAction(short id, short index) {
        SetAction(id);
        sequence = index;
    }

    int action_changes;
    int input_calls;
    int cpu_calls;
    int story_calls;
    CharacterPatternData sequence_data;
    CharacterFrameData current_frame;
};

void TestCharacterResources() {
    PlayerInfo setup;
    setup.character = 4;
    setup.palette = 2;
    setup.player_index = 1;
    setup.control_mode = Character::kPractice;
    setup.deck.push_back(123);
    setup.controller = 0;

    CharacterPatternData shared;
    g_CommonCharacterPatterns[5] = &shared;
    g_CommonCharacterTextures.push_back(111);
    int releases = capture.releases;
    int sounds = capture.sounds_released;
    {
        Fighter player(&setup);
        assert(player.owner == &player && player.controller == &player);
        assert(player.character_id == 4 && player.player_index == 1 && player.palette == 2);
        assert(!player.input_device && player.control_mode == Character::kPractice);
        assert(player.deck.initial == setup.deck && player.deck.pile == setup.deck);
        assert(player.patterns != &g_CommonCharacterPatterns && (*player.patterns)[5] == &shared);
        assert(player.textures != &g_CommonCharacterTextures && player.textures->at(0) == 111);
        player.textures->push_back(222);
        player.auxiliary_textures.push_back(222);
        player.portrait_texture = 222;
        assert(!player.sounds[0] && !player.sounds[255]);
        player.sounds[255] = 42;

        player.action_data[0] = -1;
        player.action_values[4] = 27;
        player.speed_bonus = 9;
        player.horizontal_scale = 2;
        player.base_skill_levels[3] = 2;
        player.base_skill_levels[4] = 3;
        player.guard_escape_locked = true;
        player.center_x = 11;
        player.center_y = 22;
        player.input.buttons[5] = 3;
        player.released[0] = 1;
        player.buffer_time = 6;
        player.struck_by_melee = player.can_graze_strikes = 1;
        player.graze_count = 4;
        player.ResetRound();
        assert(!player.struck_by_melee && !player.graze_count && !player.can_graze_strikes);
        assert(static_cast<RoundObjects*>(player.objects)->clears == 1);
        assert(player.position.x == 800 && player.position.y == 0 && player.direction == -1);
        assert(player.action == Character::kIdle && player.action_changes == 1);
        assert(player.hp == 10000 && player.previous_hp == 10000 && player.max_hp == 10000);
        assert(player.spirit == Character::kFullSpirit && player.spirit == player.max_spirit);
        assert(player.shadow && player.clamp_horizontal && player.clamp_vertical);
        assert(!player.cards && player.max_cards == Character::kHandSize && player.hand.empty());
        assert(player.deck.pile.empty() && player.story_duration == -1);
        assert(!player.input.buttons[5] && !player.released[0] && !player.buffer_time);
        assert(player.history.size() == Character::kHistorySize);
        assert(!player.history.front() && !player.history.back());
        assert(!player.action_data[0] && !player.action_values[4]);
        assert(!player.speed_bonus && player.horizontal_scale == 1);
        assert(!player.base_skill_levels[3] && player.base_skill_levels[4] == -1);
        assert(!player.guard_escape_locked && !player.center_x && !player.center_y);
    }
    assert(capture.releases == releases + 3 && capture.sounds_released == sounds + 1);
    assert(g_CommonCharacterTextures.size() == 1 && g_CommonCharacterTextures[0] == 111);
    assert(g_CommonCharacterPatterns[5] == &shared);

    CInputManagerEx input;
    input.held.horizontal = -2;
    input.held.buttons[7] = 6;
    BattleController device = {&input, 0};
    setup.controller = &device;
    setup.player_index = 0;
    {
        Fighter player(&setup);
        assert(player.input_device == &device && !player.control_mode);
        player.ResetRound();
        assert(player.position.x == 480 && player.direction == 1);
        assert(!input.held.horizontal && !input.held.buttons[7]);
    }
    setup.controller = 0;
    setup.control_mode = Character::kStoryOpponent;
    setup.deck.push_back(201);
    {
        Fighter player(&setup);
        SetCard(player.deck, 123, 0, 7500);
        player.deck.Find(123)->story_duration = 3600;
        SetCard(player.deck, 201, CardDefinition::kSpell, 5000);
        player.ResetRound();
        assert(player.cards == 2 && player.max_cards == 2 && player.hand[0].id == 123);
        assert(player.hp == 7500 && player.max_hp == 7500 && player.previous_hp == 10000);
        assert(player.story_duration == 3600 && player.action == Character::kStoryIdle);
        assert(player.action_changes == 2 && player.deck.pile.empty());

        player.deck.initial.pop_front();
        player.ResetRound();
        assert(static_cast<RoundObjects*>(player.objects)->clears == 2);
        assert(player.cards == 1 && player.max_cards == 1 && player.hand[0].id == 201);
        assert(player.hp == 5000 && player.max_hp == 5000 && player.story_duration == -1);
    }
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
}

void TestReadInput() {
    Fighter fighter;
    CInputManagerEx manager;
    manager.playback = true;
    BattleController device = {&manager, 0};
    fighter.input_device = &device;
    const unsigned int a = kInputFirstButton;
    const unsigned int b = a << 1;
    manager.input = kInputLeft | kInputDown | a;
    fighter.ReadInput();
    assert(fighter.input.horizontal == -1 && fighter.input.vertical == 1);
    assert(fighter.input.buttons[0] == 1 && fighter.input.buttons[4] == 0);
    manager.input = kInputLeft | a | b;
    fighter.ReadInput();
    assert(fighter.input.horizontal == -2 && fighter.input.vertical == 0);
    assert(fighter.input.buttons[0] == 2 && fighter.input.buttons[1] == 1);
    assert(fighter.input.buttons[4] == 1);

    // The previous pair survives when only B is held for two ticks.
    manager.input = b;
    fighter.ReadInput();
    assert(fighter.released[0] == 2 && fighter.input.buttons[4] == 1);
    manager.input = 0;
    fighter.ReadInput();
    assert(fighter.released[0] == 0 && fighter.released[1] == 2);
    assert(fighter.released[4] == 1 && !fighter.input.buttons[4]);
    device.control_option = 1;
    manager.input = a | b;
    fighter.ReadInput();
    assert(fighter.input.buttons[4] == 0);
    manager.input = a << 4;
    fighter.ReadInput();
    assert(fighter.input.buttons[4] == 1 && fighter.released[0] == 1);
    fighter.input_device = 0;
    fighter.ReadInput();
    assert(fighter.input.buttons[4] == 1 && fighter.released[0] == 1);
}

// Feed the original replay masks through CInputManagerEx and the character tick.
// Horizontal and vertical bits have different positions in the command history.
struct Replay {
    CInputManagerEx manager;
    BattleController device;
    Fighter fighter;

    Replay() {
        manager.playback = true;
        device.manager = &manager;
        device.control_option = 1;
        fighter.input_device = &device;
    }

    void Frame(unsigned short mask) {
        manager.input = mask;
        fighter.UpdateInput();
        assert(fighter.history.size() == Character::kHistorySize);
    }
};

void TestInputBuffer() {
    Replay replay;
    Fighter& player = replay.fighter;
    player.action = Character::kFirstSkill;
    replay.Frame(kInputLeft | kInputDown | kInputFirstButton);
    assert(player.history.back() == 0x19);
    assert(player.buffered.horizontal == -1 && player.buffered.vertical == 1);
    assert(player.buffered.buttons[0] && player.buffer_time == 9);
    replay.Frame(kInputLeft | kInputFirstButton);
    assert(player.history.back() == 1 && player.buffer_time == 8);
    assert(player.buffered.horizontal == -1 && player.buffered.vertical == 1);

    for (int i = 0; i < 8; ++i) {
        replay.Frame(0);
    }
    assert(!player.buffer_time && player.buffered.buttons[0]);
    replay.Frame(0);
    assert(!player.buffered.buttons[0] && !player.buffered.horizontal);
    player.action = Character::kIdle;
    replay.Frame(kInputFirstButton << 5);
    assert(player.history.back() == 0x200 && player.buffered.buttons[5]);
    replay.Frame(kInputFirstButton << 5);
    assert(!player.buffer_time && !player.buffered.buttons[5]);

    replay.Frame(kInputRight | kInputFirstButton | (kInputFirstButton << 4));
    player.ResetInputHistory();
    assert(player.history.size() == Character::kHistorySize);
    assert(player.history.front() == 0x12 && player.history.back() == 0x12);
}

void TestMovementCommands() {
    Replay dash;
    dash.fighter.direction = -1;
    dash.Frame(kInputRight);
    dash.Frame(0);
    dash.Frame(kInputRight);
    assert(dash.fighter.movement_commands == Character::kDoubleRight);
    for (int i = 0; i < 11; ++i) {
        dash.Frame(0);
    }
    assert(dash.fighter.movement_commands == Character::kDoubleRight);
    dash.Frame(0);
    assert(!dash.fighter.movement_commands);

    Replay jump;
    jump.fighter.direction = -1;
    jump.Frame(kInputRight | kInputDown);
    jump.Frame(kInputLeft | kInputUp);
    assert(jump.fighter.movement_commands == Character::kHighJumpForward);
    jump.Frame(kInputFirstButton << 3);
    jump.Frame(kInputFirstButton << 3);
    assert(!(jump.fighter.movement_commands & Character::kDoubleD));
    jump.Frame(0);
    jump.Frame(kInputFirstButton << 3);
    assert(jump.fighter.movement_commands & Character::kDoubleD);
}

void TestSkillCommands() {
    const int left = kInputLeft, right = kInputRight, down = kInputDown;
    const int a = kInputFirstButton, b = a << 1, c = a << 2, d = a << 3;
    Replay quarter;
    quarter.Frame(down);
    quarter.Frame(down | right);
    quarter.Frame(right | a | b);
    assert(quarter.fighter.skill_commands == 1);
    assert(!quarter.fighter.MatchCommand("236A", 4, 15));
    assert(quarter.fighter.MatchCommand("236X", 4, 15) == 1);

    // The same stored inputs are reinterpreted when the player turns.
    quarter.fighter.direction = -1;
    quarter.Frame(0);
    assert(quarter.fighter.skill_commands == 0x10);

    Replay delayed;
    delayed.Frame(right);
    delayed.Frame(down);
    delayed.Frame(right | down);
    delayed.Frame(0);
    delayed.Frame(c);
    assert(delayed.fighter.skill_commands == 0x400);
    assert(delayed.fighter.MatchCommand("623C", 4, 15));

    Replay interrupted;
    interrupted.Frame(down);
    interrupted.Frame(left | a);
    interrupted.Frame(down | right);
    interrupted.Frame(right | b);
    assert(!(interrupted.fighter.skill_commands & 0xf));

    Replay half;
    half.Frame(left);
    half.Frame(left | down);
    half.Frame(right | down);
    half.Frame(right | d);
    assert(half.fighter.skill_commands & 0x00800000);

    Replay twice;
    twice.Frame(down);
    twice.Frame(0);
    twice.Frame(down | b);
    assert(twice.fighter.skill_commands == 0x20000000);
}

void TestPracticeInput() {
    Fighter cpu;
    PracticeSettings practice;
    practice.guard = 0;
    g_PracticeSettings = &practice;
    cpu.control_mode = Character::kPractice;
    g_Difficulty = 3;
    practice.stance = PracticeSettings::kCrouch;
    practice.position = 2; // target x = 200
    cpu.position.x = 191;
    cpu.UpdateInput();
    assert(cpu.input.horizontal == 1 && !cpu.input.vertical);
    cpu.position.x = 192;
    cpu.UpdateInput();
    assert(!cpu.input.horizontal && cpu.input.vertical == 1);
    cpu.position.x = 209;
    cpu.UpdateInput();
    assert(cpu.input.horizontal == -1 && !cpu.input.vertical);
    practice.position = PracticeSettings::kRightWall;
    practice.stance = PracticeSettings::kJump;
    cpu.UpdateInput();
    assert(cpu.input.horizontal == 1 && cpu.input.vertical == -1);
    cpu.position.x = kStageWidth - kWallMargin;
    cpu.UpdateInput();
    assert(!cpu.input.horizontal && cpu.input.vertical == -1);
    practice.stance = PracticeSettings::kManual;
    practice.position = PracticeSettings::kLeftWall;
    cpu.UpdateInput();
    assert(!cpu.input.horizontal && cpu.input.vertical == -1);
    g_PracticeSettings = 0;

    cpu.control_mode = Character::kStoryOpponent;
    cpu.skill_commands = 1;
    cpu.movement_commands = Character::kDoubleRight;
    cpu.input.buttons[0] = cpu.released[5] = 1;
    g_Difficulty = 1;
    SeedRandom(123);
    cpu.UpdateInput();
    assert(cpu.story_calls == 1 && cpu.skill_commands && cpu.input.buttons[0]);
    cpu.control_mode = 0;
    g_Difficulty = 0;
    SeedRandom(123);
    cpu.UpdateInput();
    assert(cpu.cpu_calls == 1 && !cpu.skill_commands);
    assert(!cpu.input.buttons[0] && !cpu.released[5]);
    assert(cpu.movement_commands == Character::kDoubleRight);
}

void TestMovement() {
    Fighter a, b;
    a.opponent = &b;
    a.SetGroundHeight(0, kStageWidth - 1, 0);
    a.SetGroundHeight(1, 1, 7);
    a.position.x = 0.5f;
    assert(a.GroundHeight() == 7);
    a.position.x = 0.49f;
    assert(a.GroundHeight() == 0);
    a.position.x = kWallMargin;
    assert(a.WallDirection() == 1);
    a.speed.x = -5;
    a.Move();
    assert(a.position.x == kWallMargin);
    a.SetGroundHeight(45, 45, 5);
    a.SetGroundHeight(50, 50, 11);
    a.speed.x = 5;
    a.Move();
    assert(a.position.x == 45 && a.position.y == 5);
    a.Move();
    assert(a.position.x == 45 && a.position.y == 5);
    a.airborne = true;
    a.speed.y = -4;
    a.Move();
    assert(a.position.y == 1 && !a.IsGrounded() && a.OnGround());
    a.clamp_horizontal = false;
    a.direction = -1;
    a.movement_scale.x = 2;
    a.push_x = 40;
    b.recoil_x = 1;
    a.Move();
    assert(a.position.x == 33);
    b.time_stop = 1;
    a.Move();
    assert(a.position.x == 33);
    a.SetGroundHeight(0, kStageWidth - 1, 0);
}

void TestActions() {
    Fighter a, b;
    a.opponent = &b;
    b.position.x = 80;
    a.input.horizontal = 1;
    a.air_moves = a.air_dashes = 2;
    a.limit = 10;
    a.buffered.buttons[0] = 20;
    a.UpdateActions();
    assert(a.action == Character::kWalkBack && a.direction == -1);
    assert(!a.air_moves && !a.air_dashes && !a.limit);
    assert(!a.buffered.buttons[0] && a.input_calls == 1);
    a.input.vertical = 1;
    a.GroundMovement();
    a.GroundMovement();
    assert(a.action == Character::kStartCrouch && a.action_changes == 2);
    a.input.vertical = a.input.horizontal = 0;
    a.GroundMovement();
    assert(a.action == Character::kStandUp);
    a.input.vertical = -1;
    a.input.horizontal = -1;
    a.GroundMovement();
    assert(a.action == Character::kJumpForward);
    a.input.horizontal = 1;
    a.GroundMovement();
    assert(a.action == Character::kJumpForward);

    a.action = Character::kFirstHit;
    a.position.y = 8;
    a.input.buttons[2] = 1;
    a.recovery_delay = 1;
    assert(a.IsHit() && !a.InAirHitstun());
    a.UpdateActions();
    assert(a.InAirHitstun() && !a.recovery_delay);
    a.limit = 100;
    a.AirRecovery();
    assert(a.IsHit());
    a.limit = 99;
    a.AirRecovery();
    assert(a.action == Character::kRecoverBack && !a.limit);

    PracticeSettings practice;
    practice.guard = 0;
    g_PracticeSettings = &practice;
    practice.air_recovery = PracticeSettings::kForward;
    a.control_mode = Character::kPractice;
    a.AirRecovery();
    assert(a.action == Character::kRecoverForward);
    g_PracticeSettings = 0;
    a.action = Character::kLastDown;
    assert(a.IsDown() && a.IsHit());
    a.action = Character::kFirstGuard;
    assert(a.IsGuarding() && !a.IsHit());
    a.action = Character::kLastWakeup;
    assert(a.IsWakingUp());
    ++a.action;
    assert(!a.IsWakingUp());
}

class Gauge : public CInfoManagerBase {
public:
    Gauge() : count(0) {}
    virtual void Initialize() {}
    virtual void Update() {}
    virtual void Render() {}
    virtual void CreateSpiritEffect(int effect, int player, int orb) {
        assert(player == 0 && count < 8);
        orb_effects[count] = effect;
        orbs[count] = orb;
        ++count;
    }
    int count;
    int orb_effects[8];
    int orbs[8];
};

void TestCharacterPose() {
    Fighter fighter, other;
    fighter.opponent = &other;
    fighter.current_frame.origin_x = 10;
    fighter.current_frame.origin_y = 4;
    fighter.sprite.texture = 88;
    fighter.sprite.width = fighter.sprite.height = 32;
    fighter.sprite.uv_width = fighter.sprite.uv_height = 1;
    for (int i = 0; i < 4; ++i) {
        fighter.sprite.vertices[i] = SpriteVertex();
        fighter.sprite.corners[i] = fighter.sprite.transformed[i] = Vec3();
    }
    fighter.trail_time = 2;
    fighter.position.x = 200;
    fighter.position.y = 50;
    g_Camera.offset.x = 30;
    g_Camera.offset.y = 6;
    g_Camera.scale = 1;
    fighter.Transform();
    assert(capture.positions_x[0] == -10 && capture.positions_y[0] == -4);
    assert(capture.positions_x[1] == 200 && capture.positions_y[1] == -50);
    assert(capture.positions_x[2] == 30 && capture.positions_y[2] == 6);
    assert(fighter.trail.images.size() == 1);
    assert(fighter.trail.images.front().blend == Afterimage::kSubtract);
    assert(fighter.trail.images.front().sprite.texture == 88);

    fighter.action = Character::kFirstHit;
    fighter.hit_stop = 2;
    fighter.Transform();
    assert(capture.positions_x[1] == 202);
    fighter.hit_stop = 1;
    fighter.Transform();
    assert(capture.positions_x[1] == 198 && fighter.trail.images.size() == 1);
    fighter.hit_stop = 0;
    other.time_stop = 1;
    fighter.Transform();
    assert(capture.positions_x[1] == 200 && fighter.trail.images.size() == 1);
    other.time_stop = 0;
    fighter.trail_time = 0;
    fighter.Transform();
    assert(fighter.trail.images.empty());
}

void TestSkillInput() {
    Fighter fighter;
    fighter.action = Character::kLastNormal;
    fighter.spirit = 199;
    assert(!fighter.CanUseSkill());
    fighter.spirit = 200;
    assert(fighter.CanUseSkill());
    fighter.action = Character::kFirstSkill;
    assert(!fighter.CanUseSkill());
    fighter.collision = 3;
    assert(!fighter.CanUseSkill());
    fighter.collision = 1;
    assert(fighter.CanUseSkill());
    fighter.combo_flags = 0;
    fighter.rotation.z = 25;
    fighter.input.horizontal = 1;
    fighter.StartSkill(500, 9);
    assert(fighter.action == 500 && !fighter.combo_flags && fighter.rotation.z == 0);
    assert(fighter.history.front() == 2 && fighter.history.back() == 2);
    fighter.StartSkill(510, 6, 10);
    assert(fighter.action == 510 && fighter.sequence == 6 && fighter.combo_flags == 8);
    fighter.StartSpell(650, 11);
    assert(fighter.action == 650 && fighter.combo_flags == 24);
    fighter.hand.resize(2);
    fighter.cards = 2;
    fighter.hand[0].id = 6;
    fighter.hand[1].id = 9;
    for (int i = 0; i < 2; ++i) {
        fighter.hand[i].sprite.SetTexture(222, 0, 0, 64, 96);
    }
    fighter.input.buttons[4] = 1;
    assert(!fighter.TryCycleCard() && fighter.input.buttons[4] == 1);
    fighter.action = Character::kLastSkill;
    assert(fighter.TryCycleCard() && fighter.input.buttons[4] == 4);
    assert(fighter.hand[0].id == 9 && fighter.hand[1].id == 6 && fighter.cards == 2);
    assert(!fighter.TryCycleCard() && fighter.hand[0].id == 9);
    fighter.CycleCard();
    assert(fighter.hand[0].id == 6 && fighter.hand[1].id == 9);
    fighter.card_gain_scale = 1.5f;
    fighter.card_gauge = 499;
    fighter.GainCardGauge(3);
    assert(fighter.card_gauge == 503);
    fighter.GainCardGauge(-3);
    assert(fighter.card_gauge == 499);
}

void TestEscape() {
    Fighter fighter;
    Gauge gauge;
    g_InfoManager = &gauge;
    fighter.guard_escape_locked = false;
    fighter.direction = -1;
    fighter.input.vertical = -1;
    fighter.input.horizontal = 1;
    assert(fighter.TryHighJump() && fighter.action == Character::kJumpCancelBack);
    fighter.input.horizontal = -1;
    assert(fighter.TryHighJump() && fighter.action == Character::kJumpCancelForward);
    fighter.input.horizontal = 0;
    assert(fighter.TryHighJump() && fighter.action == Character::kJumpCancel);
    fighter.input.vertical = 0;
    assert(!fighter.TryHighJump());

    fighter.action = Character::kFirstGuard;
    assert(!fighter.TryGuardEscape());
    fighter.movement_commands = Character::kDoubleD;
    fighter.guard_escape_locked = true;
    assert(!fighter.TryGuardEscape());
    fighter.guard_escape_locked = false;
    fighter.input.horizontal = -1;
    assert(fighter.TryGuardEscape() && fighter.action == Character::kEscapeForward);
    assert(fighter.max_spirit == 800 && gauge.count == 1);
    fighter.action = Character::kLastGroundGuard;
    fighter.input.horizontal = 1;
    fighter.input.vertical = 1;
    assert(fighter.TryGuardEscape() && fighter.action == Character::kEscapeDownBack);
    assert(fighter.max_spirit == 600);
    fighter.action = Character::kAirGuardAction;
    assert(!fighter.TryGuardEscape());
    assert(fighter.TryAirGuardEscape() && fighter.action == Character::kEscapeAirBack);
    assert(fighter.max_spirit == 400 && gauge.count == 3);

    fighter.action = Character::kFirstGuard;
    fighter.input.horizontal = 0;
    fighter.max_spirit = 0;
    assert(!fighter.TryGuardEscape());
    fighter.weather = Character::kFreeGuardEscape;
    assert(fighter.TryGuardEscape() && fighter.action == Character::kEscapeDown);
    fighter.action = Character::kAirGuardAction;
    fighter.input.horizontal = -1;
    assert(fighter.TryAirGuardEscape() && fighter.action == Character::kEscapeAirForward);
    assert(!fighter.max_spirit && gauge.count == 3);
    g_InfoManager = 0;
}

void TestLedgeAndDirection() {
    Fighter fighter, other;
    assert(!fighter.CheckAttackTransition(false) && !fighter.CheckAttackTransition(true));
    assert(!fighter.action_changes);
    fighter.opponent = &other;
    fighter.horizontal_scale = 1.5f;
    fighter.speed_bonus = 3;
    fighter.SetHorizontalSpeed(4);
    assert(fighter.speed.x == 7.5f);
    fighter.SetHorizontalSpeed(-4);
    assert(fighter.speed.x == -7.5f);
    fighter.SetHorizontalSpeed(0);
    assert(!fighter.speed.x);
    fighter.speed.x = 15;
    other.position.x = 90;
    other.position.y = 10;
    fighter.TurnKeepingSpeed();
    assert(fighter.direction == -1 && fighter.speed.x == -15);
    fighter.TrackOpponent(30, -20);
    assert(fighter.aim_angle == -20);
    other.position.y = -10;
    fighter.TrackOpponent(30, -20);
    assert(fighter.aim_angle == 30);
    fighter.TrackOpponent(90, -90);
    assert(fabs(fighter.aim_angle - 45) < 0.001f);

    fighter.SetGroundHeight(0, kStageWidth, 0);
    fighter.position.y = kStepHeight;
    assert(!fighter.CheckLedge() && fighter.position.y == 0);
    fighter.position.y = kStepHeight + 1;
    assert(fighter.CheckLedge() && fighter.action == Character::kFalling);
    assert(fighter.speed.x == -10 && !fighter.speed.y && fighter.gravity.y == 0.5f);
    fighter.action = Character::kLastDown;
    assert(!fighter.CheckLedge() && fighter.position.y == 0);
    fighter.position.y = 100;
    fighter.action = Character::kFirstHit;
    assert(fighter.CheckLedge() && fighter.action == 71);
    assert(fighter.knockback.x == 10 && fighter.knockback.y == 0);
    fighter.action = 700;
    fighter.speed.x = 15;
    assert(fighter.CheckLedge() && fighter.action == 704 && fighter.speed.x == 10);
    fighter.airborne = true;
    assert(!fighter.CheckLedge());
    fighter.position.y = 0;
    fighter.speed.y = -1;
    assert(!fighter.IsLanding());
    fighter.airborne = false;
    assert(fighter.IsLanding());
    fighter.speed.y = 0;
    assert(!fighter.IsLanding());
}

void TestPracticeReset() {
    PracticeSettings practice;
    practice.recording.push_back(0x13);
    practice.recording_mode = PracticeSettings::kPlayback;
    practice.recording_frame = 167;
    practice.health = practice.freeze_weather = practice.guard = 1;
    practice.unknown_48 = practice.unknown_4a = 7;
    practice.unknown_49 = 8;
    practice.unknown_4b = 9;
    practice.Reset();
    assert(practice.unknown_00 == 1);
    assert(!practice.health && !practice.freeze_weather && !practice.guard);
    assert(!practice.weather && practice.spirit_level == 5);
    assert(practice.stance == PracticeSettings::kNeutral);
    assert(practice.position == PracticeSettings::kKeepPosition);
    assert(practice.guard_style == PracticeSettings::kOff);
    assert(practice.counter_hit == 1 && practice.air_recovery == PracticeSettings::kNoRecovery);
    assert(!practice.unknown_48 && !practice.unknown_4a);
    assert(practice.unknown_49 == 8 && practice.unknown_4b == 9);
    assert(practice.recording_mode == PracticeSettings::kIdle && !practice.recording_frame);
    assert(practice.recording.size() == 1 && practice.recording[0] == 0x13);
}

void TestWeatherReset() {
    WeatherManager weather;
    assert(g_WeatherManager == &weather);
    g_StageId = 5;
    g_StageWeather = 7;
    g_StageWeatherFrame = 140;
    weather.weather = 4;
    weather.current_sky = -1;
    weather.strength = 0;
    weather.tint.x = weather.tint.y = weather.tint.z = 8;
    weather.skies[g_StageId].resize(Character::kNoWeather + 1, -1);
    weather.layers.resize(2);
    weather.Reset();
    assert(weather.weather == Character::kNoWeather && g_StageWeather == Character::kNoWeather);
    assert(!g_StageWeatherFrame && weather.strength == 1);
    assert(!weather.tint.x && !weather.tint.y && !weather.tint.z);
    // Reset forces the stage sky to be selected even when it was already hidden.
    assert(weather.current_sky == -1 && weather.layers.size() == 1);
    assert(!weather.layers.front().sprite && weather.layers.front().alpha == 255);
    g_WeatherManager = 0;
}

void TestStageAndWeather() {
    BackgroundManager background;
    WeatherManager weather;
    Gauge hud;
    Fighter fighter;
    g_BackgroundManager = &background;
    assert(g_WeatherManager == &weather);
    g_InfoManager = &hud;

    weather.current_sky = -1;
    weather.weather = 0;
    weather.sprites.resize(2);
    weather.skies[5].push_back(0);
    weather.skies[5].push_back(1);
    weather.skies[5].push_back(-1);
    weather.skies[6] = weather.skies[5];
    g_WeatherEffects[1] = 123;
    g_WeatherEffects[2] = 234;
    g_WeatherId = 3;
    fighter.ChangeStage(5, 20);
    assert(capture.stage == 5 && capture.fade_frames == 20 && capture.async_stage);
    assert(weather.layers.size() == 1 && weather.current_sky == 0);
    assert(weather.layers.front().sprite == &weather.sprites[0]);
    assert(weather.layers.front().alpha == 255);
    fighter.ChangeStage(6, 0);
    assert(weather.layers.size() == 1 && weather.current_sky == 0);
    fighter.SetBackgroundOffset(-20, 73);
    assert(background.offset.x == -20 && background.offset.y == 73);

    PatternData pattern;
    pattern.frames.resize(1);
    hud.effects.patterns[123] = &pattern;
    hud.effects.patterns[234] = &pattern;
    hud.effects.textures.push_back(222);
    fighter.SetWeather(1);
    assert(g_VisibleWeather == 1 && g_WeatherId == 3);
    assert(hud.effects.active.size() == 1);
    EffectObjectBase* first = hud.effects.active.front();
    assert(first->action == 123 && !first->owner && first->screen_space);
    assert(first->position.x == 320 && first->position.y == 42);
    assert(first->layer == 1 && first->direction == 1);
    assert(first->scale.x == 4 && first->scale.y == 4 && !first->channels.alpha);
    assert(weather.weather == 1 && weather.current_sky == 1);
    assert(weather.layers.size() == 2 && weather.layers.front().sprite == &weather.sprites[1]);
    fighter.SetWeather(1);
    assert(hud.effects.active.size() == 2 && weather.layers.size() == 2);
    fighter.SetWeather(2);
    assert(hud.effects.active.back()->action == 234 && hud.effects.active.size() == 3);
    assert(weather.current_sky == -1 && weather.layers.size() == 3);
    assert(!weather.layers.front().sprite);
    assert(weather.layers.back().sprite == &weather.sprites[0]);

    g_Camera.scale = 1;
    weather.layers.back().alpha = 80;
    capture.record_sky = true;
    weather.DrawSky();
    assert(capture.sky_calls == 2 && capture.sky_color == 0x50ffffff);
    assert(!capture.rectangles && capture.address_v == D3DTADDRESS_WRAP);
    assert(capture.filter == kFilterPoint);
    weather.layers.front().alpha = 32;
    fighter.SetWeather(1);
    weather.DrawSky();
    assert(capture.sky_calls == 5 && capture.rectangles == 1);
    assert(capture.rect_color == 0x20000000);
    capture.record_sky = false;

    // The latest sky stays opaque. Older layers fade by 15 and are
    // collected on the tick after reaching zero.
    weather.layers[1].alpha = 15;
    weather.layers.back().alpha = 255;
    weather.Update();
    assert(weather.layers[0].alpha == 255 && !weather.layers[1].alpha);
    assert(weather.layers.size() == 4 && weather.layers.back().alpha == 240);
    weather.Update();
    assert(weather.layers.size() == 3 && weather.layers.back().alpha == 225);
    for (int tick = 0; tick < 16; ++tick) {
        weather.Update();
    }
    assert(weather.layers.size() == 1 && weather.layers.front().alpha == 255);

    g_WeatherId = 0;
    g_WeatherEffects.clear();
    g_InfoManager = 0;
    g_WeatherManager = 0;
    g_BackgroundManager = 0;
}

void TestScreenFade() {
    g_ScreenFade.alpha = 0.5f;
    FadeOut(0xff000000, 4);
    assert(g_ScreenFade.alpha == 0.5f && g_ScreenFade.speed == 0.25f);
    assert(g_ScreenFade.color == 0xff000000 && IsFadingOut() == 1);
    FadeIn(0xffffffff, 8);
    assert(g_ScreenFade.alpha == 0.5f && g_ScreenFade.speed == -0.125f);
    assert(g_ScreenFade.color == 0xffffffff && IsFadingOut() == 0);
    FadeOut(0x80201010, 0);
    assert(g_ScreenFade.alpha == 1 && !g_ScreenFade.speed && !IsFadingOut());
    FadeIn(0xffffffff, -1);
    assert(!g_ScreenFade.alpha && !g_ScreenFade.speed && !IsFadingOut());

    Fighter fighter;
    fighter.OverrideCameraX(true, 900);
    fighter.OverrideCameraY(true, 30);
    fighter.OverrideCameraScale(false, 0.5f);
    assert(g_Camera.lock_x && g_Camera.lock_y && !g_Camera.lock_scale);
    assert(g_Camera.fixed_position.x == 900 && g_Camera.fixed_position.y == 30);
    assert(g_Camera.fixed_scale == 0.5f);
}

void TestGuard() {
    typedef CharacterFrameData Frame;
    Fighter player, other;
    other.position.x = 120;
    player.opponent = &other;
    BattleController device = {};
    player.input_device = &device;
    unsigned int& frame = player.attack_frame->frame_flags;
    frame = Frame::kAutoGuard;
    assert(player.SelectGuard(0) == Character::kAutoGuard);
    assert(player.SelectGuard(Frame::kUnblockable) == Character::kNoGuard);
    player.guard_lock = 1;
    assert(player.SelectGuard(0) == Character::kNoGuard);
    player.guard_lock = 0;
    frame = 0;
    assert(player.SelectGuard(Frame::kStandBlock) == Character::kNoGuard);

    frame = Frame::kCanGuard;
    player.input.horizontal = 1;
    assert(player.SelectGuard(Frame::kStandBlock) == Character::kNoGuard);
    player.input.horizontal = -1;
    assert(player.SelectGuard(Frame::kStandBlock) == Character::kStandGuard);
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kWrongStandGuard);
    assert(player.SelectGuard(Frame::kStrictGuard) == Character::kNoGuard);
    player.input.vertical = 1;
    assert(player.SelectGuard(Frame::kStandBlock) == Character::kWrongCrouchGuard);
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kCrouchGuard);
    assert(player.SelectGuard(Frame::kStrictGuard) == Character::kNoGuard);
    player.input.horizontal = 0;
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kNoGuard);

    // The direction can be released while a guard is in progress, unless the
    // incoming attack explicitly requires it.
    player.action = Character::kFirstGuard;
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kCrouchGuard);
    assert(player.SelectGuard(Frame::kRequireDirection) == Character::kNoGuard);
    frame |= Frame::kAirborne;
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kNoGuard);
    assert(player.SelectGuard(Frame::kAirBlock) == Character::kAirGuard);
    frame = Frame::kCanGuard;
    player.position.y = 10;
    assert(player.SelectGuard(Frame::kAirBlock) == Character::kAirGuard);
    player.position.y = 0;
    player.action = Character::kIdle;
    player.ignore_guard_direction = true;
    assert(player.SelectGuard(Frame::kCrouchBlock) == Character::kCrouchGuard);
}

void TestCpuGuard() {
    typedef CharacterFrameData Frame;
    Fighter cpu, other;
    cpu.opponent = &other;
    other.position.x = 120;
    cpu.attack_frame->frame_flags = Frame::kCanGuard;
    // First rolls are 69, 70, 94 and 95. A failed roll leaves the stick as it was.
    g_Difficulty = 0;
    SeedRandom(123);
    assert(cpu.SelectGuard(Frame::kStandBlock) == Character::kStandGuard);
    assert(cpu.input.horizontal == -1 && cpu.input.vertical == 0);
    cpu.input.horizontal = 0;
    SeedRandom(405);
    assert(cpu.SelectGuard(Frame::kStandBlock) == Character::kNoGuard);
    g_Difficulty = 1;
    SeedRandom(37);
    assert(cpu.SelectGuard(Frame::kCrouchBlock) == Character::kCrouchGuard);
    assert(cpu.input.horizontal == -1 && cpu.input.vertical == 1);
    cpu.input.horizontal = 0;
    SeedRandom(179);
    assert(cpu.SelectGuard(Frame::kStandBlock) == Character::kNoGuard);
    g_Difficulty = 2;
    other.position.x = 80;
    assert(cpu.SelectGuard(Frame::kCrouchBlock) == Character::kCrouchGuard);
    assert(cpu.input.horizontal == 1 && cpu.input.vertical == 1);

    PracticeSettings practice;
    practice.guard = 0;
    g_PracticeSettings = &practice;
    cpu.control_mode = Character::kPractice;
    assert(cpu.SelectGuard(Frame::kStandBlock) == Character::kNoGuard);
    assert(!cpu.input.horizontal && !cpu.input.vertical);
    practice.guard = 1;
    practice.guard_style = PracticeSettings::kStanding;
    assert(cpu.SelectGuard(Frame::kCrouchBlock) == Character::kWrongStandGuard);
    practice.guard_style = PracticeSettings::kCrouching;
    cpu.action = Character::kFirstGuard;
    assert(cpu.SelectGuard(Frame::kStandBlock) == Character::kWrongCrouchGuard);
    g_PracticeSettings = 0;
}

void TestDamage() {
    Fighter owner, controller, target;
    CharacterFrameData frame;
    owner.owner = &owner;
    owner.controller = &controller;
    owner.opponent = &target;
    owner.attack_scale = target.defense_scale = controller.combo_rate = 1;
    controller.combo_flags = 0;
    owner.spell_scale = 2;
    owner.skill_scale = 0.5f;
    owner.snapshot.frame = &frame;
    frame.damage = 101;
    frame.chip_damage = 11;
    target.snapshot.hp = target.max_hp / 2;
    assert(owner.DamageScale() == 1);
    assert(fabs(owner.SnapshotDamageScale() - 0.85f) < 0.00001f);
    assert(owner.Damage() == 85 && owner.ChipDamage() == 9);

    // The current frame and HP can change after collision data was captured.
    owner.attack_frame->attack_flags = CharacterFrameData::kSpell;
    target.hp = -10;
    frame.attack_flags = CharacterFrameData::kSkill;
    target.snapshot.hp = target.max_hp;
    assert(fabs(owner.DamageScale() - 1.4f) < 0.00001f);
    assert(owner.SnapshotDamageScale() == 0.5f);
    assert(owner.Damage() == 50 && owner.ChipDamage() == 5);
    owner.skill_index = Character::kSkillCount;
    assert(owner.Damage() == 50);
    owner.skill_index = 0;
    owner.skill_levels[0] = 4;
    assert(owner.Damage() == 70);
    owner.attack_scale = 2;
    target.defense_scale = 0.75f;
    controller.combo_rate = 0.5f;
    controller.combo_flags = 0x1f;
    float combo = 0.8f * 0.8f * 0.8f * 0.85f * 0.925f;
    assert(fabs(owner.SnapshotDamageScale() - 0.7f * 0.75f * combo) < 0.00001f);
    assert(fabs(owner.DamageScale() - 1.4f * 1.4f * 0.75f * combo) < 0.00001f);
}

void TestSpirit() {
    Fighter a;
    Gauge gauge;
    g_InfoManager = &gauge;
    a.recharge_delay = 5;
    a.BreakOrbs(2);
    assert(a.spirit == 600 && a.max_spirit == 600 && !a.recharge_delay);
    assert(gauge.count == 2 && gauge.orbs[0] == 4 && gauge.orbs[1] == 3);
    assert(gauge.orb_effects[1] == Gauge::kBreakOrb);
    a.rebuild_progress = 4793;
    a.recharge_delay = 2;
    a.spirit = 100;
    a.UpdateSpirit();
    assert(a.spirit == 100 && a.max_spirit == 800 && a.recharge_delay == 1);
    assert(gauge.count == 3 && gauge.orbs[2] == 3 && gauge.orb_effects[2] == Gauge::kRestoreOrb);
    a.weather = Character::kFastRepair;
    a.UpdateSpirit();
    assert(!a.recharge_delay && a.rebuild_progress == 50);
    a.spirit_bonus = 4;
    a.weather = Character::kFastRecharge;
    g_BattleFrame = 0;
    a.UpdateSpirit();
    assert(a.spirit == 121);
    g_BattleFrame = 3;
    a.UpdateSpirit();
    assert(a.spirit == 134);
    a.time_stop = 1;
    a.UpdateSpirit();
    assert(a.spirit == 134);
    a.BreakOrbs(8);
    assert(!a.spirit && !a.max_spirit && gauge.count == 7);
    g_InfoManager = 0;
}

void TestTimers() {
    Fighter a, b;
    a.opponent = &b;
    a.time_stop = 3;
    a.pending_time_stop = 6;
    a.trail_time = 2;
    a.recoil_x = 10;
    a.hp = -5;
    a.weather_immunity = 1;
    a.max_skills = true;
    a.base_skill_levels[0] = -1;
    a.base_skill_levels[1] = 2;
    g_WeatherId = Character::kFastRecharge;
    a.BeginFrame();
    assert(a.time_stop == 6 && !a.pending_time_stop && a.trail_time == 1);
    assert(!a.hp && !a.previous_hp && !a.recoil_x && a.weather == Character::kNoWeather);
    assert(a.skill_levels[0] == 0 && a.skill_levels[1] == 4);
    a.max_skills = false;
    a.UpdateSkills();
    assert(a.skill_levels[0] == 0 && a.skill_levels[1] == 2);
    a.hit_stop = 1;
    b.time_stop = 1;
    a.UpdateTimers();
    assert(a.hit_stop == 1);
    b.time_stop = 0;
    a.UpdateTimers();
    assert(!a.hit_stop && a.weather_immunity == 1);
    a.attack_frame->frame_flags = CharacterFrameData::kNoThrow;
    SetCard(a.deck, 10, 0, 1);
    a.deck.pile.push_back(10);
    a.AddCardGauge(501);
    assert(a.card_gauge == 500);
    a.UpdateTimers();
    assert(a.throw_immunity == 10 && !a.weather_immunity);
    assert(!a.card_gauge && a.cards == 1 && a.hand.front().id == 10);
    assert(capture.sound_count == 1 && capture.sound == Character::kCardSound);
    a.control_mode = Character::kStoryOpponent;
    a.AddCardGauge(100);
    assert(!a.card_gauge);
}

void TestDeck() {
    BattleDeck deck;
    CardDeck selected;
    for (int i = 0; i < 20; ++i) {
        selected.push_back(i);
    }
    deck.SetDeck(&selected);
    deck.SetDeck(0);
    assert(deck.initial == selected && deck.pile == selected);
    assert(deck.Draw() == 0);
    deck.Return(31);
    assert(deck.Draw() == 31 && deck.Draw() == 1);
    deck.Reset(false);
    assert(deck.pile == selected);

    SeedRandom(123);
    deck.Reset(true);
    const short shuffled[] = {
        0, 11, 12, 3, 16, 17, 15, 2, 5, 10, 19, 18, 6, 1, 8, 7, 13, 4, 14, 9
    };
    for (int i = 0; i < 20; ++i) {
        assert(deck.Draw() == shuffled[i]);
    }
    assert(deck.Draw() == -1 && deck.initial == selected);

    for (int i = 1; i < 4; ++i) {
        deck.initial[i] = 0;
    }
    deck.Reset(true);
    assert(deck.pile.size() == 20);
    deck.initial[4] = 0;
    deck.Reset(true);
    assert(deck.pile.empty());
    deck.initial.pop_back();
    deck.Reset(true);
    assert(deck.pile.empty());
    deck.Reset(false);
    assert(deck.pile.size() == 19);

    // Deck loading invokes the catalogue reader for the selected ids. Loading
    // the full story list clears the previous definitions and texture handles.
    g_CharacterNames[0] = "sample";
    deck.initial.clear();
    deck.initial.push_back(101);
    deck.initial.push_back(102);
    int releases = capture.releases;
    assert(deck.Load(0, false, false));
    assert(deck.skill_cards[2] == 102 && !deck.skill_cards[1]);
    assert(deck.Load(0, true, true));
    assert(capture.releases == releases + 1);
    assert(!deck.Find(102) && !deck.skill_cards[2] && deck.Find(203));
    assert(deck.LoadAll(0, true, false));
    assert(deck.textures.empty());
}

void TestHandAndBanner() {
    Fighter player;
    Gauge hud;
    CardBanner& banner = hud.card_banners[1];
    player.player_index = 1;
    g_InfoManager = &hud;
    banner.Initialize(&player.deck, 1);
    assert(!banner.active && banner.background.texture == g_CardBannerTexture);
    assert(capture.width == 290 && capture.height == 40);
    int draws = capture.draws;
    banner.Render();
    assert(capture.draws == draws);

    SetCard(g_SystemCards, 100, 0, 4);
    assert(player.deck.Find(100) == &g_SystemCards[100]);
    SetCard(player.deck, 100, CardDefinition::kSkill, 2);
    SetCard(player.deck, 202, 2, 3);
    player.deck.definitions[202].name.assign(40, 'a');
    assert(player.deck.Find(100)->type == CardDefinition::kSkill);
    player.deck.pile.push_back(100);
    player.deck.pile.push_back(202);
    player.deck.pile.push_back(100);
    player.deck.pile.push_back(100);
    while (!player.deck.pile.empty()) {
        player.DrawCard();
    }
    assert(player.cards == 4 && player.hand.front().cost == 1 && player.hand[1].cost == 3);
    assert(player.hand[1].sprite.texture == 202 && capture.width == 64 && capture.height == 96);
    player.weather = Character::kCheaperCards;
    player.UseCard(1, 0, 1);
    assert(player.cards == 2 && player.hand[0].id == 100 && player.hand[1].id == 100);
    assert(player.used_cards.size() == 1 && player.used_cards.front() == 202);
    assert(player.cut_in.phase == SpellCutIn::kEntering);
    assert(banner.active && !banner.time && banner.alpha == 15 && banner.text_alpha == 5);
    assert(capture.width == 272 && capture.height == 16 && capture.y == 12);
    assert(capture.origin_x == 270 && capture.origin_y == 9);
    banner.Render();
    assert(capture.draws == draws + 2);
    assert(capture.translate_x == 620 && capture.translate_y == 380);
    for (int i = 0; i < 81; ++i) {
        banner.Update();
    }
    assert(banner.active && banner.alpha == 255 && banner.text_alpha == 255);
    assert(banner.scale == 1 && banner.y == 55.5f);
    banner.Update();
    assert(!banner.active && banner.time == 82);
    for (int i = 0; i < 51; ++i) {
        banner.Update();
    }
    assert(!banner.alpha && !banner.text_alpha && banner.x == -510);
    banner.Render();
    assert(capture.draws == draws + 2);

    // A discounted one-card use still consumes one. A cost override can
    // exceed the remaining hand. A zero duration hides the banner.
    player.UseCard(0, 0, 0);
    assert(player.cards == 1 && !banner.active);
    player.UseCard(0, 5, 0);
    assert(!player.cards && player.hand.empty() && player.used_cards.size() == 3);
    player.UseCard(0, 1, 0);
    assert(player.used_cards.size() == 3);
    g_SystemCards.clear();
    g_InfoManager = 0;
}

void TestDrawLimits() {
    Fighter player;
    player.card_gauge = 500;
    player.DrawCard();
    assert(player.card_gauge == 500);
    player.deck.pile.push_back(42);
    player.DrawCard();
    assert(!player.card_gauge && !player.cards && player.deck.pile.empty());
    SetCard(player.deck, 7, 0, 1);
    player.deck.pile.assign(6, 7);
    for (int i = 0; i < 6; ++i) {
        player.DrawCard();
    }
    assert(player.hand.size() == 5 && player.cards == 5 && player.deck.pile.size() == 1);
    player.ReshuffleHand();
    assert(player.cards == 5 && player.hand.size() == 5 && player.deck.pile.size() == 1);
}

void TestCutIn() {
    g_CharacterNames[0] = "sample";
    {
        SpellCutIn cut_in;
        cut_in.Load(0, 1);
        assert(cut_in.texture == 222 && cut_in.sprite.texture == 222);
        assert(capture.width == 320 && capture.height == 256);
        assert(cut_in.sprite.transform.scale.x == -1 && cut_in.sprite.transform.scale.y == 1);
        cut_in.Render();
        assert(!capture.draws);
        cut_in.Start();
        assert(cut_in.alpha == 128 && cut_in.sprite.vertices[0].color == 0x80ffffff);
        cut_in.Update();
        cut_in.Render();
        assert(capture.draws == 1 && capture.translate_x == 1184 && capture.translate_y == 32);
        for (int i = 0; i < 30; ++i) {
            cut_in.Update();
        }
        assert(cut_in.phase == SpellCutIn::kHolding && !cut_in.time && cut_in.x == 704);
        cut_in.Update();
        for (int i = 0; i < 64; ++i) {
            cut_in.Update();
        }
        assert(cut_in.phase == SpellCutIn::kFading && !cut_in.alpha);
        cut_in.Update();
        assert(cut_in.phase == SpellCutIn::kHidden);
    }
    assert(capture.releases == 1);
}

void TestInfoEffects() {
    Gauge hud;
    g_InfoManager = &hud;
    InfoEffectObject effect;
    FrameData frame;
    effect.frame_data = &frame;
    effect.position.x = effect.position.y = 0;
    effect.direction = 1;

    effect.action = 10;
    effect.InitializeAction();
    assert(effect.screen_space && effect.slide_direction == 0);
    assert(effect.scale.x == 2 && effect.scale.y == 2);
    effect.action = 15;
    effect.InitializeAction();
    assert(effect.scale.x == 0.5f && effect.scale.y == 0.5f);
    effect.action = 20;
    effect.InitializeAction();
    assert(effect.channels.alpha == 128);
    int sounds = capture.sound_count;
    effect.action = 22;
    effect.InitializeAction();
    assert(capture.sound == 44 && capture.sound_count == sounds + 1);

    effect.action = 32;
    effect.InitializeAction();
    assert(effect.center.x == 20 && effect.center.y == -33);
    assert(effect.slide_direction == 1);
    hud.slide_time = 60;
    effect.Transform();
    assert(capture.translate_y == 400);
    effect.action = 315;
    effect.InitializeAction();
    assert(effect.scale.x == 5 && effect.scale.y == 5 && !effect.channels.alpha);
    assert(!effect.phase && effect.slide_direction == -1);
    effect.Transform();
    assert(capture.translate_y == -400);
    effect.action = 900;
    effect.InitializeAction();
    assert(effect.slide_direction == 0);
    g_InfoManager = 0;
}

void TestSystemCards() {
    CardReader reader;
    int released = capture.releases;
    g_CardBannerTexture = 0;
    assert(reader.LoadSystemCards(0x60, 0x60, 0xff));
    const FontStyle& style = g_CardFont.style;
    assert(style.height == 14 && style.weight == FW_LIGHT && style.outline);
    assert(!style.spacing && style.line_spacing == 2);
    assert(style.red_top == 255 && style.green_top == 255 && style.blue_top == 255);
    assert(style.red_bottom == 0x60 && style.green_bottom == 0x60 && style.blue_bottom == 0xff);
    assert(g_CardBannerTexture == 333);
    assert(g_SystemCards.count(1) && g_SystemCardTextures.size() == 1);
    g_SystemCardTextures.push_back(222);
    reader.ReleaseSystemCards();
    assert(g_SystemCards.empty() && g_SystemCardTextures.empty());
    assert(capture.releases == released + 2 && capture.banners_released == 1);
}

} // namespace

#include "hud_checks.h"
#include "practice_checks.h"
#include "move_checks.h"
#include "phase_checks.h"
#include "load_character.h"
#include "system_checks.h"
#include "common_checks.h"
#include "state_checks.h"
#include "action_checks.h"
#include "event_checks.h"

int main() {
    TestReadInput();
    TestInputBuffer();
    TestMovementCommands();
    TestSkillCommands();
    TestPracticeInput();
    TestMovement();
    TestActions();
    TestGuard();
    TestCpuGuard();
    TestDamage();
    TestSpirit();
    TestTimers();
    TestCutIn();
    TestDeck();
    TestHandAndBanner();
    TestDrawLimits();
    TestCharacterPose();
    TestSkillInput();
    TestEscape();
    TestLedgeAndDirection();
    TestPracticeReset();
    TestPracticeUpdate();
    TestWeatherReset();
    TestStageAndWeather();
    TestScreenFade();
    TestSystemCards();
    TestCharacterResources();
    TestInfoEffects();
    TestComboDisplay();
    TestPlayerHud();
    TestStoryHud();
    TestMovementCancels();
    TestCardActions();
    TestSharedCollision();
    TestCharacterSetup();
    TestCharacterLoad();
    TestStoryCards();
    TestRemoveTopCard();
    TestCardCosts();
    TestWeatherAnnounce();
    TestSystemEffects();
    TestEffectSetup();
    TestHitEffects();
    TestWeatherParticles();
    TestLimitEffect();
    TestRoundSignal();
    TestWeatherHud();
    TestTrackSlide();
    TestJumpSetup();
    TestKnockbackSetup();
    TestImpactAndItems();
    TestStateWeather();
    TestStateItems();
    TestStateParticles();
    TestStoryHover();
    TestCommonSlides();
    TestCommonAirHit();
    TestCommonWakeup();
    TestCommonItemUpdates();
    TestStoryEntry();
    TestCommonEvents();
    TestStageEvents();
    return 0;
}
