#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "../support/hud_design.h"

#include "battle/battle_manager.h"
#include "battle/character_object_manager.h"
#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/alice.h"
#include "fighters/aya.h"
#include "fighters/chirno.h"
#include "fighters/iku.h"
#include "fighters/komachi.h"
#include "fighters/marisa.h"
#include "fighters/meirin.h"
#include "fighters/namazu.h"
#include "fighters/object_trail.h"
#include "fighters/patchouli.h"
#include "fighters/reimu.h"
#include "fighters/remilia.h"
#include "fighters/sakuya.h"
#include "fighters/sanae.h"
#include "fighters/suika.h"
#include "fighters/suwako.h"
#include "fighters/tenshi.h"
#include "fighters/udonge.h"
#include "fighters/utsuho.h"
#include "fighters/youmu.h"
#include "fighters/yukari.h"
#include "fighters/yuyuko.h"
#include "input/profile.h"
#include "input/progress.h"
#include "sound/track.h"

// Use the real controllers, character constructors, card handlers and object
// pools. Neither character scripts nor projectile updates run in this fixture.
#define INPUT_FIXTURE(Fighter, Object)                                        \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                   \
    void Fighter::Update() { assert(false); }                                 \
    void Fighter::InitializeAction() { assert(false); }                       \
    void Fighter::CpuInput() { assert(false); }                               \
    void Fighter::StoryInput() { assert(false); }                             \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }     \
    void Object::InitializeAction() { assert(attack_frame == frame_data); }   \
    void Object::Update() { assert(false); }

INPUT_FIXTURE(Reimu, ReimuObject)
INPUT_FIXTURE(Marisa, MarisaObject)
INPUT_FIXTURE(Sakuya, SakuyaObject)
INPUT_FIXTURE(Alice, AliceObject)
INPUT_FIXTURE(Patchouli, PatchouliObject)
INPUT_FIXTURE(Youmu, YoumuObject)
INPUT_FIXTURE(Remilia, RemiliaObject)
INPUT_FIXTURE(Yuyuko, YuyukoObject)
INPUT_FIXTURE(Yukari, YukariObject)
INPUT_FIXTURE(Suika, SuikaObject)
INPUT_FIXTURE(Udonge, UdongeObject)
INPUT_FIXTURE(Aya, AyaObject)
INPUT_FIXTURE(Komachi, KomachiObject)
INPUT_FIXTURE(Iku, IkuObject)
INPUT_FIXTURE(Tenshi, TenshiObject)
INPUT_FIXTURE(Sanae, SanaeObject)
INPUT_FIXTURE(Chirno, ChirnoObject)
INPUT_FIXTURE(Meirin, MeirinObject)
INPUT_FIXTURE(Utsuho, UtsuhoObject)
INPUT_FIXTURE(Suwako, SuwakoObject)
INPUT_FIXTURE(Namazu, NamazuObject)
#undef INPUT_FIXTURE

void Utsuho::Draw() { assert(false); }
void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

PlayerProfile* Profile(int) { assert(false); return 0; }
CBattleManagerBase* g_BattleManager;
std::map<unsigned int, short> g_TrackLabels;
unsigned int CurrentTrackKey() { assert(false); return 0; }

void Character::RemoveTopCard() { assert(false); }
void SoundManager::Play(ResourceHandle) { assert(false); }
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }
GameProgress* GetGameProgress() { assert(false); return 0; }
void GameProgress::RecordStoryCard(int, int, int) { assert(false); }
void GameProgress::CompleteStoryCard(int, int, int, int) { assert(false); }

namespace {

struct Setup : public PlayerInfo {
    explicit Setup(int character_id) {
        character = character_id;
        palette = player_index = control_mode = 0;
        controller = 0;
    }
};

class Hud : public CInfoManagerBase {
public:
    virtual void Initialize() { assert(false); }
    virtual void Update() { assert(false); }
    virtual void Render() { assert(false); }
    virtual void CreateSpiritEffect(int, int, int) { assert(false); }
};

template <class Fighter>
class Player : public Fighter {
public:
    explicit Player(Setup* setup) : Fighter(setup), attempts(0), back_at_start(0) {
        this->pattern = &active;
        this->attack_frame = &frame;
        frame.anchor_x = frame.anchor_y = 0;
        frame.unknown_a0[0] = 0;
        this->opponent = 0;
        this->ResetRound();
        attempts = 0;
        active.move_lock = 0;
        frame.frame_flags = CharacterFrameData::kCanCancel;
    }

    // Stop at the point where the game would load the new animation.
    virtual void SetAction(short action) {
        this->action = action;
        this->sequence = 0;
        back_at_start = this->action_data[0];
        ++attempts;
    }

    virtual void SetAction(short action, short sequence) {
        SetAction(action);
        SetSequence(sequence);
    }

    virtual void SetSequence(short sequence) {
        this->sequence = sequence;
    }

    CharacterPatternData active;
    CharacterFrameData frame;
    int attempts;
    short back_at_start;
};

void TestMovement() {
    Setup setup(kReimu);
    Player<Reimu> p(&setup);
    p.active.move_lock = 10;
    p.frame.frame_flags = CharacterFrameData::kCanJumpCancel;
    p.input.vertical = -1;
    p.input.horizontal = 1;
    p.HandleInput();
    assert(p.action == Character::kJumpCancelForward && p.attempts == 1);
}

void TestPriority() {
    Setup setup(kReimu);
    Player<Reimu> p(&setup);
    p.hand.resize(2);
    p.hand[0].id = 200;
    p.hand[1].id = 201;
    p.hand[0].cost = p.hand[1].cost = 1;
    p.cards = 2;
    p.input.buttons[4] = p.input.buttons[5] = 1;
    p.skill_commands = 730;
    p.HandleInput();
    assert(p.hand.front().id == 201 && p.hand.back().id == 200);
    assert(p.input.buttons[4] == 4 && p.attempts == 0);

    p.HandleInput();
    assert(p.action == 730 && p.attempts == 1);
    p.frame.frame_flags = 0;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == Character::kIdle && p.attempts == 1);

    p.frame.frame_flags = CharacterFrameData::kCanCancel;
    p.skill_commands = 2;
    p.grayscale_time = 1;
    p.HandleInput();
    assert(p.action == Character::kIdle && p.attempts == 1);
    p.grayscale_time = 0;
    p.HandleInput();
    assert(p.action == 601 && p.attempts == 2);
}

template <class Fighter>
void TestAirDashes(int id, int sequence) {
    Setup setup(id);
    Player<Fighter> p(&setup);
    p.position.y = 120;
    p.action = Character::kAirDashBack;
    p.sequence = sequence - 1;
    p.movement_commands = Character::kDoubleLeft;
    p.HandleInput();
    assert(!p.air_moves && !p.attempts);
    p.sequence = sequence;
    p.HandleInput();
    assert(p.air_moves == 1 && p.attempts == 1);
    p.action = Character::kFalling;
    p.air_moves = 2;
    p.weather = Character::kNoWeather;
    p.HandleInput();
    assert(p.action == Character::kFalling && p.air_moves == 2);
    p.weather = Character::kExtraAirMove;
    p.HandleInput();
    assert(p.action == Character::kAirDashBack && p.air_moves == 3);
}

// Feed a full motion through playback and command recognition. The last
// direction and button share one tick. Each fighter maps 236C independently.
template <class Fighter>
void TestQuarterCircle(int id, int direction, short expected) {
    CInputManagerEx controller;
    controller.playback = true;
    BattleController input = {&controller, 0};
    Setup setup(id);
    setup.controller = &input;
    Player<Fighter> p(&setup);
    p.direction = static_cast<char>(direction);
    if (id == kSuwako) p.frame.unknown_a0[0] = 1;
    const unsigned short forward = direction > 0 ? kInputRight : kInputLeft;
    controller.input = kInputDown;
    p.UpdateInput();
    controller.input = kInputDown | forward;
    p.UpdateInput();
    controller.input = forward | (kInputFirstButton << 2);
    p.UpdateInput();
    assert(p.skill_commands == 4 && p.buffered.buttons[2] == 1);
    p.HandleInput();
    assert(p.action == expected && p.attempts == 1);
    assert(p.skill_chain_count == 1 && p.rotation.z == 0);
    assert(p.history.front() == (direction > 0 ? 66 : 65));
    assert(p.history.back() == p.history.front());
}

void TestSkillChain() {
    Setup setup(kNamazu);
    Player<Namazu> p(&setup);
    p.weather = Character::kSkillChain;
    g_WeatherTimer = 100;
    p.active.move_lock = 101;
    p.action = 500;
    p.skill_commands = 0x400 | 0x20;
    p.collision = Character::kParried;
    p.HandleInput();
    assert(!p.attempts && g_WeatherTimer == 100);
    p.collision = Character::kHitContact;
    p.spirit = Character::kOrbCapacity - 1;
    p.HandleInput();
    assert(!p.attempts && g_WeatherTimer == 100);
    ++p.spirit;
    p.skill_levels[7] = 1;
    p.HandleInput();
    assert(p.action == 566 && p.skill_used[3] && !p.skill_used[0]);
    // VC8 multiplies by the single-precision value 0.9f using x87 before truncating.
    assert(p.skill_chain_count == 1 && g_WeatherTimer == 89 && (p.combo_flags & 8));
    p.HandleInput();
    assert(p.action == 500 && p.skill_used[0] && p.skill_chain_count == 2);
    assert(g_WeatherTimer == 80 && p.attempts == 2);
    p.HandleInput();
    assert(p.attempts == 2 && p.skill_chain_count == 2);
    p.active.move_lock = 100;
    p.HandleInput();
    assert(p.action == 566 && p.attempts == 3 && p.skill_chain_count == 2);
    g_WeatherTimer = 0;
}

void TestAlternateLocks() {
    Setup setup(kYuyuko);
    Player<Yuyuko> p(&setup);
    CharacterPatternData blocked;
    blocked.action_lock = 0;
    p.active.move_lock = 1;
    p.skill_levels[11] = 1;
    p.skill_commands = 0x400;

    // The C version tests the B version's lock even though it starts 571.
    (*p.patterns)[571] = &blocked;
    p.HandleInput();
    assert(p.action == 571);
    (*p.patterns)[570] = &blocked;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == 561);
    p.airborne = true;
    p.action = Character::kIdle;
    p.skill_commands = 0x4000;
    p.skill_levels[2] = 1;
    (*p.patterns)[543] = &blocked;
    p.HandleInput();
    assert(p.action == 543);
}

void TestAyaChain() {
    Setup setup(kAya);
    Player<Aya> p(&setup);
    p.action = 500;
    p.collision = Character::kHitContact;
    p.active.move_lock = 101;
    p.position.y = 200;
    p.skill_commands = 0x2000;
    p.skill_levels[7] = 1;
    p.skill_levels[3] = 0;
    p.skill_used[2] = 1;
    p.HandleInput();
    assert(p.action == 500 && !p.attempts);
    p.skill_used[2] = 0;
    p.HandleInput();
    assert(p.action == 567 && !p.skill_used[2] && p.skill_used[3]);
    p.action = Character::kFalling;
    p.active.move_lock = 0;
    p.position.y = 481;
    p.skill_commands = 0x40000000;
    p.HandleInput();
    assert(p.action == Character::kFalling);
    p.position.y = 480;
    p.HandleInput();
    assert(p.action == 540);
}

void TestAyaAirSkillLock() {
    for (int button = 0; button < 2; ++button) {
        Setup setup(kAya);
        Player<Aya> p(&setup);
        assert(!p.skill_105_locked);
        p.action = Character::kFalling;
        p.position.y = 200;
        p.skill_commands = 0x20 << button;
        p.skill_levels[5] = 1;
        p.skill_105_locked = 1;
        p.HandleInput();
        assert(p.action == Character::kFalling && !p.attempts);
        p.skill_105_locked = 0;
        p.HandleInput();
        assert(p.action == 527 + button && p.attempts == 1 && p.skill_used[1]);
    }
}

void TestAliceStock() {
    Setup setup(kAlice);
    Player<Alice> p(&setup);
    p.skill_levels[7] = 1;
    p.skill_commands = 0x20000000;
    p.doll_counts[Alice::kStored] = 2;
    p.HandleInput();
    assert(p.action == 568);
    p.action = Character::kIdle;
    p.doll_counts[Alice::kStored] = 3;
    p.HandleInput();
    assert(p.action == 566);

    p.action = Character::kIdle;
    p.skill_commands = 0x40000000;
    p.doll_counts[Alice::kStored] = 1;
    p.HandleInput();
    assert(p.action == 565);
    p.position.y = 50;
    p.action = Character::kFalling;
    p.HandleInput();
    assert(p.action == 567);
    p.action = Character::kFalling;
    p.doll_counts[Alice::kStored] = 0;
    p.HandleInput();
    assert(p.action == Character::kFalling);
}

void TestYukariStock() {
    Setup setup(kYukari);
    Player<Yukari> p(&setup);
    p.skill_commands = 0x2000; // 421B
    p.skill_levels[11] = 1;
    p.skill_111_count = 1;
    p.HandleInput();
    assert(!p.attempts);
    p.skill_levels[11] = 2;
    p.HandleInput();
    assert(p.action == 570);
    p.action = Character::kFalling;
    p.position.y = 50;
    p.skill_111_count = 2;
    p.skill_levels[11] = 3;
    p.HandleInput();
    assert(p.attempts == 1);
    p.skill_levels[11] = 4;
    p.HandleInput();
    assert(p.action == 572);

    p.action = Character::kFalling;
    p.skill_commands = 0x4000; // 421C needs an existing object.
    p.skill_111_count = 0;
    p.HandleInput();
    assert(p.attempts == 2);
    p.skill_111_count = 1;
    p.HandleInput();
    assert(p.action == 573);

    p.action = Character::kFalling;
    p.skill_commands = 0x40;
    p.skill_levels[6] = 1;
    p.skill_106_count = 2;
    p.HandleInput();
    assert(p.attempts == 3);
    p.skill_106_count = 1;
    p.HandleInput();
    assert(p.action == 548);
}

void TestYoumuFollowUp() {
    Setup setup(kYoumu);
    Player<Youmu> p(&setup);
    p.action = 541;
    p.spirit = 0;
    p.skill_commands = 0x20;
    p.AnimationObject::frame = 6;
    p.HandleInput();
    assert(!p.attempts);
    p.AnimationObject::frame = 7;
    p.HandleInput();
    assert(p.action == 540 && p.sequence == 1 && p.attempts == 1);

    p.AnimationObject::frame = 6;
    p.HandleInput();
    assert(p.action == 540 && p.sequence == 2 && p.attempts == 2);
    p.sequence = 1;
    p.skill_commands = 0x40;
    p.skill_levels[2] = 2;
    p.HandleInput();
    assert(p.action == 540 && p.sequence == 6 && p.attempts == 3);
}

void TestRemiliaTiming() {
    Setup setup(kRemilia), right(kNamazu);
    Player<Remilia> p(&setup);
    Player<Namazu> other(&right);
    p.opponent = &other;
    p.action = 321;
    p.collision = Character::kHitContact;
    p.input.buttons[0] = 2;
    p.AnimationObject::frame = 7;
    p.HandleInput();
    assert(p.action == 300);
    p.action = 321;
    ++p.AnimationObject::frame;
    p.HandleInput();
    assert(p.action == 322);
    p.action = 306;
    p.collision = Character::kHitContact;
    p.position.y = 60;
    p.HandleInput();
    assert(p.action == 325);
}

void TestMarisaShots() {
    Setup setup(kMarisa);
    Player<Marisa> p(&setup);
    p.unknown_890[1] = 1;
    p.input.buttons[1] = 2;
    p.HandleInput();
    assert(p.action == 420 && p.attempts == 2);
    p.action = Character::kIdle;
    p.input.buttons[1] = 0;
    p.input.buttons[2] = 2;
    p.HandleInput();
    assert(p.action == 430 && p.attempts == 3);
    p.action = Character::kIdle;
    p.unknown_890[0] = 50;
    p.HandleInput();
    assert(p.action == 410 && p.attempts == 4);
}

void TestSanaeCooldowns() {
    Setup setup(kSanae);
    Player<Sanae> p(&setup);
    p.assist_cooldowns[0] = 1;
    p.assist_cooldowns[1] = 0;
    p.input.buttons[2] = 2;
    p.input.horizontal = 1;
    p.HandleInput();
    assert(p.action == 410);
    p.action = Character::kIdle;
    p.input.horizontal = -1;
    p.HandleInput();
    assert(p.action == 413);
    p.action = Character::kFalling;
    p.position.y = 80;
    p.HandleInput();
    assert(p.action == 417);

    p.action = Character::kFalling;
    p.input.buttons[2] = 0;
    p.skill_commands = 0x400;
    p.HandleInput();
    assert(p.attempts == 3);
    p.assist_cooldowns[0] = 0;
    p.HandleInput();
    assert(p.action == 543);
}

void TestUdongeCopies() {
    Setup setup(kUdonge);
    Player<Udonge> p(&setup);
    p.action = 320;
    p.collision = Character::kHitContact;
    p.AnimationObject::frame = 6;
    p.input.buttons[0] = 2;
    p.HandleInput();
    assert(p.action == 321 && !p.opacity);
    assert(p.objects->Active().size() == 1);
    CharacterObject* first = p.objects->Active().front();
    assert(first->action == 848 && first->parameters[1] == 6 && first->parameters[2] == 1);
    p.AnimationObject::frame = 3;
    p.HandleInput();
    assert(p.action == 322 && p.objects->Active().size() == 2);
    CharacterObject* next = p.objects->Active().back();
    assert(next->parameters[1] == 3 && next->parameters[2] == 2);

    p.action = Character::kFalling;
    p.position.y = 50;
    p.skill_levels[4] = 1;
    p.skill_commands = 4;
    p.HandleInput();
    assert(p.action == 508 && p.skill_used[1] && !p.skill_used[0]);
}

void TestIkuGuard() {
    Hud hud;
    g_InfoManager = &hud;
    Setup setup(kIku);
    Player<Iku> p(&setup);
    p.hand.resize(2);
    p.hand[0].cost = p.hand[1].cost = 5;
    p.hand[0].id = 200;
    p.hand[1].id = 201;
    p.cards = 2;
    p.unknown_89c[1] = 1;
    p.input.buttons[5] = 1;
    p.action = Character::kAirGuardAction;
    p.HandleInput();
    assert(p.cards == 2 && !p.attempts);
    p.action = Character::kLastGroundGuard;
    p.HandleInput();
    assert(p.cards == 1 && p.hand.front().id == 201);
    assert(p.action == 608 && p.sequence == 3);
    p.action = Character::kAirGuardAction;
    p.position.y = 50;
    p.HandleInput();
    assert(!p.cards && p.hand.empty());
    assert(p.action == 608 && p.sequence == 4);

    // Even an unsupported spell blocks a simultaneous air motion.
    p.hand.resize(1);
    p.hand[0].cost = 1;
    p.hand[0].id = 201;
    p.cards = 1;
    p.action = Character::kFalling;
    p.skill_levels[5] = 1;
    p.skill_commands = 0x400;
    p.HandleInput();
    assert(p.action == Character::kFalling && p.cards == 1);
    p.input.buttons[5] = 0;
    p.HandleInput();
    assert(p.action == 528);
    g_InfoManager = 0;
}

void TestSuwakoStances() {
    Setup setup(kSuwako);
    Player<Suwako> p(&setup);
    p.skill_commands = 0x400;
    p.HandleInput();
    assert(p.action == 520 && !p.sequence);
    p.action = Character::kIdle;
    p.frame.unknown_a0[0] = 1;
    p.HandleInput();
    assert(p.action == 522 && p.sequence == 6);
    p.action = Character::kIdle;
    p.frame.unknown_a0[0] = 2;
    p.HandleInput();
    assert(p.action == 522 && !p.sequence);
    p.action = Character::kIdle;
    p.input.vertical = -1;
    p.HandleInput();
    assert(p.action == Character::kJumpCancel && p.sequence == 4);

    p.input.vertical = 0;
    p.skill_commands = 0x20;
    p.skill_levels[4] = 1;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == 507);
    p.frame.unknown_a0[0] = 0;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == 505);

    // In the leaf stance neutral and forward C both select 412.
    p.skill_commands = 0;
    p.input.buttons[2] = 2;
    p.frame.unknown_a0[0] = 2;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == 412);
    p.input.horizontal = 1;
    p.action = Character::kIdle;
    p.HandleInput();
    assert(p.action == 412);

    // Only dash sequence 1 takes priority over a leaf shot.
    p.action = Character::kDashForward;
    p.sequence = 2;
    p.HandleInput();
    assert(p.action == 412);
    p.input.buttons[2] = 0;
    const short dash_actions[] = {305, 408, 418};
    for (int button = 0; button < 3; ++button) {
        p.input.buttons[button] = 2;
        p.action = Character::kDashForward;
        p.sequence = 1;
        p.HandleInput();
        assert(p.action == dash_actions[button]);
        p.input.buttons[button] = 0;
    }
}

void TestFifthColumn() {
    Setup setup(kPatchouli);
    Player<Patchouli> p(&setup);
    p.skill_commands = 0x4000; // 421C
    p.skill_levels[9] = 1;
    p.HandleInput();
    assert(p.action == 585 && p.skill_used[4] && p.skill_chain_count == 1);
    p.action = Character::kIdle;
    p.skill_levels[14] = 1;
    p.HandleInput();
    assert(p.action == 591 && p.skill_chain_count == 1);

    p.action = Character::kIdle;
    p.skill_commands = 0;
    p.input.buttons[1] = 2;
    p.input.horizontal = -1;
    p.HandleInput();
    assert(p.action == 407);
    p.action = Character::kFalling;
    p.position.y = 50;
    p.HandleInput();
    assert(p.action == 409);
}

void TestGroundVariant() {
    Setup setup(kSakuya);
    Player<Sakuya> p(&setup);
    CharacterPatternData blocked;
    blocked.action_lock = 0;
    p.active.move_lock = 1;
    p.skill_levels[8] = 1;
    p.skill_commands = 0x400;
    p.HandleInput();
    assert(p.action == 510);

    // The 623C follow-up checks 510's lock regardless of which action starts.
    p.action = Character::kIdle;
    p.unknown_894[3] = 1;
    (*p.patterns)[511] = &blocked;
    p.HandleInput();
    assert(p.action == 511);
    p.action = Character::kIdle;
    (*p.patterns)[510] = &blocked;
    p.HandleInput();
    assert(p.action == 501);
}

void TestBackShot() {
    Setup setup(kSuika);
    Player<Suika> p(&setup);
    p.direction = 1;
    p.input.horizontal = -1;
    p.input.buttons[2] = 2;
    p.action_data[0] = 0;
    p.HandleInput();
    assert(p.action == 410 && p.back_at_start == 0 && p.action_data[0] == 1);
    p.action = Character::kFalling;
    p.position.y = 50;
    p.action_data[0] = 0;
    p.HandleInput();
    assert(p.action == 414 && p.back_at_start == 1 && p.action_data[0] == 1);
}

void TestAirSpell() {
    Setup setup(kChirno);
    Player<Chirno> p(&setup);
    p.position.y = 50;
    p.input.buttons[5] = 1;
    p.hand.resize(1);
    p.hand[0].id = 203;
    p.hand[0].cost = 1;
    p.cards = 1;
    p.HandleInput();
    assert(p.action == 603 && p.sequence == 2 && p.attempts == 1);
}

void TestDirectionalCombo() {
    Setup setup(kMeirin);
    Player<Meirin> p(&setup);
    p.action = 321;
    p.collision = Character::kHitContact;
    p.input.buttons[0] = 2;
    p.input.horizontal = 1;
    p.active.move_lock = 101;
    p.HandleInput();
    assert(p.action == 323);

    p.action = 321;
    p.buffered.vertical = 1;
    p.HandleInput();
    assert(p.action == 324);
    p.action = 303;
    p.input.vertical = 1;
    p.HandleInput();
    assert(p.action == 303 && p.attempts == 3);
}

void TestTenshiSkill() {
    Setup setup(kTenshi);
    Player<Tenshi> p(&setup);
    CharacterPatternData blocked;
    blocked.action_lock = 0;
    p.active.move_lock = 1;
    p.skill_commands = 0x40000000; // Down, neutral, down + C
    p.skill_levels[5] = 1;
    p.HandleInput();
    assert(p.action == 525);
    p.action = Character::kIdle;
    p.unknown_91a = 1;
    p.HandleInput();
    assert(p.action == 527);

    // Even with the second stage active, a locked 527 falls back to 525.
    p.action = Character::kIdle;
    (*p.patterns)[527] = &blocked;
    p.HandleInput();
    assert(p.action == 525);
    p.action = Character::kIdle;
    p.position.y = 50;
    p.HandleInput();
    assert(p.action == 529);
    p.action = Character::kIdle;
    p.skill_levels[11] = 1;
    p.skill_commands = 0x400;
    p.unknown_92c = true;
    p.HandleInput();
    assert(p.action == Character::kIdle);
    p.unknown_92c = false;
    p.HandleInput();
    assert(p.action == 573);
}

void TestCards() {
    Setup setup(kReimu);
    Player<Reimu> p(&setup);
    Hud hud;
    PatternData pattern;
    CEffectManager<EffectObject> effects;
    g_EffectManager = &effects;
    g_InfoManager = &hud;
    pattern.frames.resize(1);
    effects.textures.push_back(222);
    effects.patterns[71] = effects.patterns[131] = &pattern;
    hud.card_banners[0].Initialize(&p.deck, 0);
    SetCard(p.deck, 106, CardDefinition::kSkill, 1);
    p.hand.resize(1);
    p.hand[0].id = 106;
    p.hand[0].cost = 1;
    p.cards = 1;
    p.input.buttons[5] = 1;
    p.active.move_lock = 51;
    p.HandleInput();
    assert(p.cards == 1 && p.attempts == 0);
    p.active.move_lock = 50;
    p.HandleInput();
    assert(!p.cards && p.hand.empty() && p.used_cards.back() == 106);
    assert(p.action == 545 && p.skill_106_active && p.skill_used[2]);
    assert(p.base_skill_levels[6] == 1 && p.skill_levels[6] == 1);
    assert(effects.active.back()->action == 131);

    p.action = Character::kIdle;
    p.input.buttons[5] = 0;
    p.skill_commands = 0x4000;
    p.HandleInput();
    assert(p.action == Character::kIdle);
    p.ResetRound();
    assert(!p.skill_106_active);
    p.skill_commands = 0x4000;
    p.skill_levels[6] = 1;
    p.HandleInput();
    assert(p.action == 546 && p.skill_106_active);

    // An unknown spell clears Reimu's command history only on the ground.
    p.action = Character::kIdle;
    p.input.buttons[5] = 1;
    p.skill_commands = 0;
    p.hand.resize(1);
    p.hand[0].id = 203;
    p.hand[0].cost = 1;
    p.cards = 1;
    p.history.front() = 5;
    p.airborne = true;
    p.HandleInput();
    assert(p.history.front() == 5 && p.action == Character::kIdle);
    p.airborne = false;
    p.HandleInput();
    assert(!p.history.front() && p.action == Character::kIdle);
    g_EffectManager = 0;
    g_InfoManager = 0;
}

template <class Fighter>
void TestStrikes(int id, float reach, short last_combo) {
    Setup left(id), right(kNamazu);
    Player<Fighter> p(&left);
    Player<Namazu> other(&right);
    p.opponent = &other;
    p.timer_524 = 1;
    p.skill_commands = 2;
    other.position.x = p.position.x + reach;
    p.buffered.buttons[0] = 1;
    p.buffer_time = 4;
    p.rotation.z = 20;
    p.HandleInput();
    assert(p.action == 300 && !p.buffered.buttons[0] && !p.buffer_time && !p.rotation.z);

    p.collision = Character::kHitContact;
    p.released[0] = 2;
    p.AnimationObject::frame = 8;
    for (short action = id == kIku ? 321 : 320; action <= last_combo; ++action) {
        p.HandleInput();
        assert(p.action == action);
    }
    p.action = Character::kIdle;
    other.position.x += 1;
    p.released[0] = 3;
    p.HandleInput();
    assert(p.action == Character::kIdle);
    p.input.buttons[0] = 2;
    p.HandleInput();
    assert(p.action == 301);

    p.action = Character::kIdle;
    p.input.buttons[0] = 0;
    p.buffered.buttons[0] = 1;
    p.buffered.vertical = 1;
    p.buffered.horizontal = -1;
    p.direction = -1;
    p.HandleInput();
    assert(p.action == (id == kSuwako ? 331 : 304));
    p.action = Character::kFalling;
    p.position.y = 200;
    p.input.buttons[0] = 2;
    p.input.vertical = -1;
    p.HandleInput();
    assert(p.action == 309);
}

template <class Fighter>
void TestShots(int id, short forward_b, short forward_c, short down_c = 416) {
    Setup setup(id);
    Player<Fighter> p(&setup);
    p.input.buttons[1] = 2;
    p.input.horizontal = 1;
    p.spirit = Character::kOrbCapacity - 1;
    p.HandleInput();
    assert(!p.attempts);
    ++p.spirit;
    p.HandleInput();
    assert(p.action == forward_b);
    p.action = Character::kIdle;
    p.input.buttons[1] = 0;
    p.input.buttons[2] = 2;
    p.HandleInput();
    assert(p.action == forward_c);
    p.action = Character::kFalling;
    p.position.y = 50;
    p.input.vertical = 1;
    p.HandleInput();
    assert(p.action == down_c);
}

} // namespace

int main() {
    CharacterPatternData available;
    available.action_lock = 100;
    // Include the background objects and gauges created in ResetRound,
    // plus the poses Udonge spawns during her A chain.
    available.frames.resize(1);
    available.frames[0].width = available.frames[0].height = 32;
    available.frames[0].duration = 5;
    available.previous = available.next = 0;
    available.loop = false;
    g_CommonCharacterPatterns[990] = &available;
    g_CommonCharacterPatterns[996] = &available;
    g_CommonCharacterPatterns[848] = &available;
    g_CommonCharacterTextures.push_back(111);
    for (int i = 0; i <= 799; ++i) {
        g_CommonCharacterPatterns[i] = &available;
    }
    TestMovement();
    TestPriority();
    TestAirDashes<Reimu>(kReimu, 2);
    TestAirDashes<Marisa>(kMarisa, 2);
    TestAirDashes<Sakuya>(kSakuya, 2);
    TestAirDashes<Alice>(kAlice, 2);
    TestAirDashes<Patchouli>(kPatchouli, 2);
    TestAirDashes<Youmu>(kYoumu, 2);
    TestAirDashes<Remilia>(kRemilia, 2);
    TestAirDashes<Yuyuko>(kYuyuko, 1);
    TestAirDashes<Yukari>(kYukari, 2);
    TestAirDashes<Suika>(kSuika, 2);
    TestAirDashes<Udonge>(kUdonge, 2);
    TestAirDashes<Aya>(kAya, 2);
    TestAirDashes<Komachi>(kKomachi, 2);
    TestAirDashes<Iku>(kIku, 2);
    TestAirDashes<Tenshi>(kTenshi, 2);
    TestAirDashes<Sanae>(kSanae, 2);
    TestAirDashes<Chirno>(kChirno, 2);
    TestAirDashes<Meirin>(kMeirin, 2);
    TestAirDashes<Utsuho>(kUtsuho, 2);
    TestAirDashes<Suwako>(kSuwako, 2);
    TestAirDashes<Namazu>(kNamazu, 1);
    TestQuarterCircle<Reimu>(kReimu, 1, 501);
    TestQuarterCircle<Marisa>(kMarisa, 1, 561);
    TestQuarterCircle<Sakuya>(kSakuya, 1, 541);
    TestQuarterCircle<Alice>(kAlice, -1, 501);
    TestQuarterCircle<Patchouli>(kPatchouli, -1, 501);
    TestQuarterCircle<Youmu>(kYoumu, -1, 500);
    TestQuarterCircle<Remilia>(kRemilia, 1, 501);
    TestQuarterCircle<Yuyuko>(kYuyuko, -1, 521);
    TestQuarterCircle<Yukari>(kYukari, -1, 501);
    TestQuarterCircle<Suika>(kSuika, 1, 501);
    TestQuarterCircle<Udonge>(kUdonge, -1, 501);
    TestQuarterCircle<Aya>(kAya, 1, 500);
    TestQuarterCircle<Komachi>(kKomachi, 1, 501);
    TestQuarterCircle<Iku>(kIku, 1, 501);
    TestQuarterCircle<Tenshi>(kTenshi, 1, 541);
    TestQuarterCircle<Sanae>(kSanae, 1, 501);
    TestQuarterCircle<Chirno>(kChirno, -1, 501);
    TestQuarterCircle<Meirin>(kMeirin, -1, 561);
    TestQuarterCircle<Utsuho>(kUtsuho, -1, 521);
    TestQuarterCircle<Suwako>(kSuwako, -1, 541);
    TestQuarterCircle<Namazu>(kNamazu, -1, 521);
    TestSkillChain();
    TestAlternateLocks();
    TestTenshiSkill();
    TestDirectionalCombo();
    TestAirSpell();
    TestGroundVariant();
    TestFifthColumn();
    TestAliceStock();
    TestYukariStock();
    TestYoumuFollowUp();
    TestRemiliaTiming();
    TestMarisaShots();
    TestSanaeCooldowns();
    TestUdongeCopies();
    TestIkuGuard();
    TestSuwakoStances();
    TestAyaChain();
    TestAyaAirSkillLock();
    TestBackShot();
    TestCards();
    TestStrikes<Reimu>(kReimu, 120, 322);
    TestStrikes<Marisa>(kMarisa, 90, 322);
    TestStrikes<Sakuya>(kSakuya, 90, 322);
    TestStrikes<Alice>(kAlice, 140, 322);
    TestStrikes<Patchouli>(kPatchouli, 120, 321);
    TestStrikes<Youmu>(kYoumu, 90, 323);
    TestStrikes<Remilia>(kRemilia, 90, 322);
    TestStrikes<Yuyuko>(kYuyuko, 180, 321);
    TestStrikes<Yukari>(kYukari, 120, 322);
    TestStrikes<Suika>(kSuika, 160, 322);
    TestStrikes<Udonge>(kUdonge, 90, 322);
    TestStrikes<Aya>(kAya, 90, 322);
    TestStrikes<Komachi>(kKomachi, 140, 322);
    TestStrikes<Iku>(kIku, 120, 323);
    TestStrikes<Tenshi>(kTenshi, 140, 321);
    TestStrikes<Sanae>(kSanae, 120, 322);
    TestStrikes<Chirno>(kChirno, 60, 322);
    TestStrikes<Meirin>(kMeirin, 110, 322);
    TestStrikes<Utsuho>(kUtsuho, 180, 322);
    TestStrikes<Suwako>(kSuwako, 90, 321);
    TestStrikes<Namazu>(kNamazu, 180, 321);
    TestShots<Reimu>(kReimu, 401, 410);
    TestShots<Marisa>(kMarisa, 401, 411);
    TestShots<Sakuya>(kSakuya, 401, 411);
    TestShots<Alice>(kAlice, 401, 411);
    TestShots<Patchouli>(kPatchouli, 401, 411);
    TestShots<Youmu>(kYoumu, 401, 411);
    TestShots<Remilia>(kRemilia, 401, 410);
    TestShots<Yuyuko>(kYuyuko, 400, 411);
    TestShots<Yukari>(kYukari, 400, 411);
    TestShots<Suika>(kSuika, 401, 411, 414);
    TestShots<Udonge>(kUdonge, 401, 411);
    TestShots<Aya>(kAya, 401, 411);
    TestShots<Komachi>(kKomachi, 401, 411);
    TestShots<Iku>(kIku, 401, 411);
    TestShots<Tenshi>(kTenshi, 401, 411);
    TestShots<Sanae>(kSanae, 401, 411);
    TestShots<Chirno>(kChirno, 401, 411);
    TestShots<Meirin>(kMeirin, 401, 411, 414);
    TestShots<Utsuho>(kUtsuho, 401, 411);
    TestShots<Suwako>(kSuwako, 401, 411);
    TestShots<Namazu>(kNamazu, 400, 411);
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
