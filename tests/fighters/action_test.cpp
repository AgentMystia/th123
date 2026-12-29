#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/alice.h"
#include "fighters/aya.h"
#include "fighters/komachi.h"
#include "fighters/meirin.h"
#include "fighters/object_trail.h"
#include "fighters/sanae.h"

#include <cstring>

// Use real fighter construction, animation dispatch, action initialization and
// sequence changes. No input, animation tick or visual trail runs in this test.
#define ACTION_FIXTURE(Fighter, Object)                                          \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                      \
    void Fighter::Update() { assert(false); }                                   \
    void Fighter::HandleInput() { assert(false); }                              \
    void Fighter::CpuInput() { assert(false); }                                 \
    void Fighter::StoryInput() { assert(false); }                               \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }        \
    void Object::InitializeAction() { assert(attack_frame == frame_data); }      \
    void Object::Update() { assert(false); }

ACTION_FIXTURE(Alice, AliceObject)
ACTION_FIXTURE(Aya, AyaObject)
ACTION_FIXTURE(Komachi, KomachiObject)
ACTION_FIXTURE(Meirin, MeirinObject)
ACTION_FIXTURE(Sanae, SanaeObject)
#undef ACTION_FIXTURE

void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

static ResourceHandle played_sound;
void SoundManager::Play(ResourceHandle id) { played_sound = id; }
ResourceHandle SoundManager::Load(const char*) { assert(false); return 0; }

namespace {

struct Setup : public PlayerInfo {
    explicit Setup(int id) {
        character = id;
        player_index = palette = 0;
        controller = 0;
        control_mode = 0;
    }
};

void Prepare(CharacterEx& fighter) {
    std::memset(fighter.sounds, 0, sizeof(ResourceHandle) * Character::kSoundCount);
    fighter.opponent = &fighter;
    fighter.ResetRound();
    assert(fighter.action == Character::kIdle);
    assert(fighter.frame == 0 && fighter.duration == 5);
    assert(fighter.attack_frame == fighter.frame_data);
}

void CheckMovement(CharacterEx& fighter, float forward, float back) {
    fighter.SetAction(Character::kWalkForward);
    assert(fighter.speed.x == forward);
    fighter.SetAction(Character::kWalkBack);
    assert(fighter.speed.x == back);
    // The idle action uses the shared initializer.
    fighter.SetAction(Character::kIdle);
    assert(fighter.speed.x == 0 && fighter.gravity.y == 0);
}

void CheckFlight(CharacterEx& fighter, int id, float speed, float center_y) {
    fighter.scale.x = 2;
    fighter.rotation.z = 30;
    fighter.action_data[3] = 5;
    fighter.action_values[4] = -15;
    fighter.speed.x = 8;
    fighter.speed.y = -3;
    fighter.SetAction(static_cast<short>(id));
    assert(fighter.scale.x == 1 && !fighter.rotation.z);
    assert(!fighter.speed.x && !fighter.speed.y && fighter.gravity.y == 0.6f);
    assert(!fighter.center.x && fighter.center.y == center_y);
    assert(fighter.action_values[0] == speed && !fighter.action_values[4]);
    assert(!fighter.action_data[3]);
}

void CheckGroundAttack(CharacterEx& fighter) {
    fighter.speed.x = 7;
    fighter.speed.y = 3;
    fighter.preserve_speed = true;
    fighter.collision = AttackObject::kBlocked;
    fighter.collision_limit = 0;
    fighter.SetAction(300);
    assert(fighter.collision == AttackObject::kNoContact && fighter.collision_limit == 1);
    assert(fighter.speed.x == 7 && fighter.speed.y == 3);
    fighter.preserve_speed = false;
    fighter.SetAction(300);
    assert(!fighter.speed.x && !fighter.speed.y);
}

void MarkCounters(CharacterEx& fighter) {
    for (int i = 0; i < 5; ++i) {
        fighter.action_data[i] = static_cast<short>(100 + i);
    }
}

void TestAlice() {
    Setup setup(kAlice);
    Alice fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -6);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckGroundAttack(fighter);

    MarkCounters(fighter);
    fighter.speed.x = 12;
    fighter.speed.y = -6;
    fighter.SetAction(507);
    assert(fighter.speed.x == 3 && fighter.speed.y == -1.5f && !fighter.gravity.y);
    assert(fighter.collision == AttackObject::kHitContact);
    assert(!fighter.action_data[0] && !fighter.action_data[1]);
    assert(fighter.action_data[2] == 102 && !fighter.action_data[3] && !fighter.action_data[4]);

    fighter.SetAction(408);
    assert(fighter.speed.x == 7.5f);
    fighter.speed.x = 11;
    fighter.SetAction(418);
    assert(fighter.speed.x == 11);
    fighter.SetAction(565);
    assert(fighter.unknown_8bc && !fighter.speed.x);
    fighter.SetAction(567);
    assert(!fighter.unknown_8bc);

    int before = capture.sound_count;
    fighter.SetAction(798);
    assert(capture.sound_count == before + 1 && capture.sound == 31);
    assert(fighter.speed.x == 12 && !fighter.speed.y && fighter.gravity.y == 0.5f);
}

void TestKomachi() {
    Setup setup(kKomachi);
    Komachi fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);

    MarkCounters(fighter);
    fighter.SetAction(415);
    assert(!fighter.action_data[3] && fighter.action_data[4] == 104);
    fighter.SetAction(414);
    assert(!fighter.action_data[4] && fighter.action_data[2] == 102);
    fighter.SetAction(525);
    assert(fighter.skill_index == 5 && fighter.collision_limit == 8);
    fighter.SetAction(526);
    assert(fighter.skill_index == 5 && fighter.collision_limit == 12);
    fighter.SetAction(551);
    assert(fighter.skill_index == 10 && fighter.action_values[0] == 1);
    fighter.SetAction(550);
    assert(fighter.skill_index == 10 && fighter.action_values[0] == 0);
}

void TestMeirin() {
    Setup setup(kMeirin);
    Meirin fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckFlight(fighter, Character::kFlight, 12, 95);
    CheckGroundAttack(fighter);

    fighter.skill_levels[0] = 2;
    fighter.SetAction(500);
    assert(fighter.skill_index == 0 && !fighter.sequence && fighter.duration == 5);
    fighter.skill_levels[0] = 3;
    fighter.SetAction(501);
    assert(fighter.sequence == 3 && fighter.frame == 0 && fighter.duration == 8);
    fighter.sounds[5] = 36;
    fighter.SetAction(798);
    assert(played_sound == 36 && fighter.speed.x == 15 && fighter.gravity.y == 0.5f);
}

void TestAya() {
    Setup setup(kAya);
    Aya fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 5.5f, -5.5f);
    CheckFlight(fighter, 217, 12, 95);
    CheckGroundAttack(fighter);

    // This attack advances its animation once even at initial entry.
    fighter.SetAction(408);
    assert(fighter.speed.x == 17 && fighter.sequence_time == 1 && fighter.frame_time == 1);
    fighter.speed.x = 0.25f;
    fighter.InitializeAction();
    assert(!fighter.speed.x && fighter.frame_time == 2);
    fighter.SetAction(418);
    assert(fighter.action_values[0] == 25 && !fighter.gravity.y && !fighter.speed.y);
    fighter.speed.x = 20;
    fighter.speed.y = -10;
    fighter.SetAction(562);
    assert(fighter.skill_index == 3 && fighter.speed.x == 2 && fighter.speed.y == -1);
    fighter.sounds[14] = 80;
    fighter.SetAction(797);
    assert(played_sound == 80 && fighter.speed.x == 6 && fighter.speed.y == -30);
}

void TestSanae() {
    Setup setup(kSanae);
    Sanae fighter(&setup);
    Prepare(fighter);
    CheckMovement(fighter, 6, -5);
    CheckGroundAttack(fighter);

    // Ordinary flight keeps the entry velocity, unlike the alternate launch.
    fighter.speed.x = 9;
    fighter.speed.y = -3;
    fighter.SetAction(Character::kFlight);
    assert(fighter.action_values[0] == 3 && fighter.gravity.y == 0.6f);
    assert(fighter.speed.x == 9 && fighter.speed.y == -3);
    CheckFlight(fighter, 217, 12, 95);

    fighter.assist_active[0] = fighter.assist_active[1] = true;
    fighter.SetAction(400);
    assert(!fighter.assist_active[0] && fighter.assist_active[1]);
    fighter.SetAction(416);
    assert(!fighter.assist_active[1] && fighter.gravity.y == 0.05f);
    fighter.accumulated_damage = 123;
    fighter.SetAction(610);
    assert(!fighter.accumulated_damage && !fighter.action_values[0] && !fighter.action_values[1]);
}

} // namespace

int main() {
    // Four linked single-frame sequences make a sequence change observable
    // through the active frame and duration, without loading a pattern file.
    CharacterPatternData patterns[4];
    for (int i = 0; i < 4; ++i) {
        patterns[i].frames.resize(1);
        patterns[i].frames.front().duration = static_cast<short>(5 + i);
        patterns[i].loop = false;
        patterns[i].previous = i ? &patterns[i - 1] : 0;
        patterns[i].next = i < 3 ? &patterns[i + 1] : 0;
    }
    const int ids[] = {
        0, 4, 5, 214, 217, 300, 400, 408, 414, 415, 416, 418, 500, 501, 507, 525, 526,
        550, 551, 562, 565, 567, 610, 797, 798, 996
    };
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
        g_CommonCharacterPatterns[ids[i]] = &patterns[0];
    }
    g_CommonCharacterTextures.push_back(111);
    TestAlice();
    TestKomachi();
    TestMeirin();
    TestAya();
    TestSanae();
    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
