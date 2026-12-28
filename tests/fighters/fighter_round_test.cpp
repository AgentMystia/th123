#include "../battle/test_support.h"

#include "battle/player_info.h"
#include "core/character_id.h"
#include "fighters/object_trail.h"
#include "fighters/patchouli.h"
#include "fighters/sanae.h"
#include "fighters/suwako.h"
#include "fighters/utsuho.h"
#include "fighters/youmu.h"
#include "../support/direct_input_stub.h"

#include <stdio.h>

// Keep each real constructor, object pool, round reset and animation dispatch.
// No input or action script should run while we observe the first frame.
#define ROUND_FIXTURE(Fighter, Object)                                          \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                     \
    void Fighter::Update() { assert(false); }                                  \
    void Fighter::InitializeAction() { assert(frame_data == attack_frame); }    \
    void Fighter::HandleInput() { assert(false); }                             \
    void Fighter::CpuInput() { assert(false); }                                \
    void Fighter::NoCardInput() { assert(false); }                             \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }       \
    void Object::InitializeAction() { assert(frame_data == attack_frame); }     \
    void Object::Update() { assert(false); }

ROUND_FIXTURE(Patchouli, PatchouliObject)
ROUND_FIXTURE(Sanae, SanaeObject)
ROUND_FIXTURE(Suwako, SuwakoObject)
ROUND_FIXTURE(Utsuho, UtsuhoObject)
ROUND_FIXTURE(Youmu, YoumuObject)
#undef ROUND_FIXTURE

void Utsuho::Draw() { assert(false); }
void AttackObject::DrawCollision() { assert(false); }
ObjectTrail::~ObjectTrail() { assert(false); }
void ObjectTrail::Advance() { assert(false); }
void ObjectTrail::Draw() { assert(false); }

namespace {

struct Setup : public PlayerInfo {
    Setup(int id, char side) {
        character = id;
        palette = 0;
        player_index = side;
        control_mode = 0;
        controller = 0;
    }
};

void TestExtraSkill() {
    Setup setup(kPatchouli, 0);
    Patchouli fighter(&setup);
    fighter.base_skill_levels[4] = 3;
    fighter.ResetRound();
    for (int i = 0; i < 5; ++i)
        assert(fighter.base_skill_levels[i] == 0);
    assert(fighter.base_skill_levels[5] == -1);
    assert(fighter.objects->Active().empty());
}

void TestDelayedPose() {
    Setup setup(kYoumu, 0);
    Youmu fighter(&setup);
    fighter.ResetRound();
    assert(fighter.poses.empty() && !fighter.current_pose.frame);
    fighter.center.x = 7;
    fighter.center.y = -3;
    fighter.scale.x = 0.5f;
    fighter.scale.y = 2;
    fighter.rotation.x = 10;
    fighter.rotation.y = 20;
    fighter.rotation.z = 30;
    for (int i = 0; i < 65; ++i) {
        fighter.position.x = static_cast<float>(i);
        fighter.position.y = -fighter.position.x;
        fighter.direction = i & 1 ? 1 : -1;
        fighter.current_pose.unknown_29 = i == 64;
        fighter.UpdateState();
        assert(!fighter.current_pose.unknown_29);
    }
    assert(fighter.poses.size() == 60);
    const Youmu::Pose& recent = fighter.poses.front();
    assert(recent.frame == fighter.attack_frame);
    assert(recent.position.x == 64 && recent.position.y == -64 && recent.direction == -1);
    assert(recent.center.x == 7 && recent.center.y == -3);
    assert(recent.scale.x == 0.5f && recent.scale.y == 2);
    assert(recent.rotation.x == 10 && recent.rotation.y == 20 && recent.rotation.z == 30);
    assert(recent.unknown_29 && !fighter.poses[1].unknown_29);
    assert(fighter.poses.back().position.x == 5 && fighter.poses.back().direction == 1);

    // The round hook invalidates the live pose without clearing the deque.
    fighter.ResetRound();
    assert(!fighter.current_pose.frame && fighter.poses.size() == 60);
}

void CheckSpawn(const Character& fighter, const CharacterObject& object, int action,
                int x, int y, int layer, int part) {
    assert(object.owner == &fighter && object.controller == &fighter);
    assert(object.source == &fighter && !object.source_object);
    assert(object.action == action && object.layer == layer);
    assert(object.position.x == x && object.position.y == y);
    assert(object.direction == (fighter.player_index ? -1 : 1));
    assert(object.parameters && !object.parameters[0] && !object.parameters[1]);
    assert(object.parameters[2] == part);
}

void TestGauges(char side) {
    static const int parts[] = {2, 1, 3, 5, 7, 8};
    static const int left[] = {152, 56, 161, 256, 161, 256};
    static const int top[] = {375, 376, 422, 422, 422, 422};
    Setup setup(kSanae, side);
    Sanae fighter(&setup);
    fighter.opponent = &fighter;
    for (int round = 0; round < 2; ++round) {
        fighter.wind_speed = 6;
        fighter.wind_angle = 100;
        fighter.wind_direction = -1;
        fighter.assist_cooldowns[1] = 50;
        fighter.assist_durations[0] = 90;
        fighter.ResetRound();
        assert(!fighter.wind_speed && !fighter.wind_angle && !fighter.wind_direction);
        assert(!fighter.assist_cooldowns[1] && !fighter.assist_durations[0]);
        const std::list<CharacterObject*>& active = fighter.objects->Active();
        assert(active.size() == 6);
        int i = 0;
        for (std::list<CharacterObject*>::const_iterator it = active.begin(); it != active.end(); ++it) {
            CheckSpawn(fighter, **it, 996, side ? 640 - left[i] : left[i], top[i], 3, parts[i]);
            ++i;
        }
    }

    fighter.control_mode = Character::kStoryOpponent;
    fighter.deck.initial.push_back(201);
    SetCard(fighter.deck, 201, CardDefinition::kSpell, 5000);
    fighter.ResetRound();
    assert(fighter.action == Character::kStoryIdle && fighter.hp == 5000);
    assert(fighter.objects->Active().empty());
}

void TestAttachments(char side) {
    Setup setup(kSuwako, side);
    Suwako frog(&setup);
    frog.opponent = &frog;
    frog.ResetRound();
    assert(frog.objects->Active().size() == 1);
    CheckSpawn(frog, *frog.objects->Active().front(), 990, side ? 800 : 480, 0, -1, 4);

    setup.character = kUtsuho;
    int releases = capture.releases;
    {
        Utsuho raven(&setup);
        assert(raven.limit_effects == (side == 1));
        raven.opponent = &frog;
        raven.ResetRound();
        assert(raven.objects->Active().size() == 1);
        CheckSpawn(raven, *raven.objects->Active().front(), 990, side ? 783 : 497, -9, 1, 0);
    }
    assert(capture.releases == releases + 1);
}

} // namespace

int main() {
    CharacterPatternData pattern;
    pattern.frames.resize(1);
    pattern.frames[0].duration = 5;
    pattern.frames[0].width = pattern.frames[0].height = 32;
    pattern.frames[0].anchor_x = 17;
    pattern.frames[0].anchor_y = 9;
    pattern.loop = false;
    pattern.previous = pattern.next = 0;
    g_CommonCharacterPatterns[Character::kIdle] = &pattern;
    g_CommonCharacterPatterns[Character::kStoryIdle] = &pattern;
    g_CommonCharacterPatterns[990] = &pattern;
    g_CommonCharacterPatterns[996] = &pattern;
    g_CommonCharacterTextures.push_back(111);

    TestExtraSkill();
    TestDelayedPose();
    TestGauges(0);
    TestGauges(1);
    TestAttachments(0);
    FILE* ini = fopen("configex123.ini", "wb");
    assert(ini && fputs("[etc]\r\nlimit=1\r\n", ini) >= 0 && !fclose(ini));
    TestAttachments(1);

    g_CommonCharacterPatterns.clear();
    g_CommonCharacterTextures.clear();
    return 0;
}
