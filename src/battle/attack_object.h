#pragma once

#include "battle/animation.h"
#include "battle/collision.h"

#include <list>
#include <map>

class CharacterFrameData : public FrameData {
public:
    enum FrameFlag {
        kStanding = 0x00000001,
        kCrouching = 0x00000002,
        kAirborne = 0x00000004,
        kCanGuard = 0x00000010,
        kCanCancel = 0x00000020,
        // Bit 6 marks a destructible object or a fighter vulnerable to counters.
        kDestructible = 0x00000040,
        kCounterVulnerable = kDestructible,
        kFullArmor = 0x00000080,
        kHalfArmor = 0x00000100,
        kAutoGuard = 0x00000200,
        kGraze = 0x00000400,
        kNoThrow = 0x00000800,
        kThrowInvincible = 0x00001000,
        kStrikeInvincible = 0x00002000,
        kProjectileInvincible = 0x00004000,
        kReflector = 0x00080000,
        kNoAirRecovery = 0x00100000,
        kCanJumpCancel = 0x00200000,
        kRotateHitboxes = 0x00400000,
        kRotateHurtboxes = 0x00800000,
        kExtraHurtbox = 0x01000000
    };

    enum AttackFlag {
        kHighReaction = 0x00000001,
        kStandBlock = 0x00000002,
        kCrouchBlock = 0x00000004,
        kAirBlock = 0x00000008,
        kUnblockable = 0x00000010,
        kIgnoreArmor = 0x00000020,
        kStrictGuard = 0x00000040,
        kThrow = 0x00000080,
        kCanCounter = 0x00000400,
        kSkill = 0x00000800,
        kSpell = 0x00001000,
        kIgnoreReflection = 0x00020000,
        kIgnoreProjectileImmunity = 0x00040000,
        kRequireDirection = 0x00080000,
        kHitOwnSide = 0x00100000,
        kProjectile = 0x00400000,
        kUngrazable = 0x00800000,
        kGrazeCostsSpirit = 0x01000000
    };

    // The vector loader copies an empty frame into each slot before assigning
    // the owning pointers. A populated frame cannot be shared by copying it.
    CharacterFrameData();
    virtual ~CharacterFrameData() throw();

    short damage;
    short rate;
    short chip_damage;
    short spirit_damage;
    short recovery_delay;
    // Applied to the defender's counter at +0x4bc by the hit resolver.
    short stagger_damage;
    short limit;
    short attacker_hit_stop;
    short defender_hit_stop;
    short attacker_block_stop;
    short defender_block_stop;
    short hit_card_gain;
    short block_card_gain;
    // A zero selects the regular reaction for this level and stance.
    unsigned short air_hit_action;
    unsigned short ground_hit_action;
    float knockback_x;
    float knockback_y;
    short hit_sound;
    short hit_effect;
    char hit_level;
    unsigned char combo_flags;
    unsigned int frame_flags;
    unsigned int attack_flags;
    Box* pushbox;
    std::vector<Box> hurtboxes;
    std::vector<Box> hitboxes;
    // One entry per hitbox. A non-null entry gives a precomputed diagonal's edges.
    std::vector<BoxEdges*> hit_edges;
    // Frame-local attachment point. Mirror X with the facing direction.
    int anchor_x;
    int anchor_y;
    // Both effect points use frame coordinates. Meirin's paired orbs follow
    // the point at 0x98 in sequence 0 and the point at 0x90 in sequence 1.
    int secondary_effect_x;
    int secondary_effect_y;
    int effect_x;
    int effect_y;
    short unknown_a0[3];
};

TH123_SIZE(CharacterFrameData, 0xa8);
TH123_OFFSET(CharacterFrameData, damage, 0x1c);
TH123_OFFSET(CharacterFrameData, spirit_damage, 0x22);
TH123_OFFSET(CharacterFrameData, stagger_damage, 0x26);
TH123_OFFSET(CharacterFrameData, attacker_hit_stop, 0x2a);
TH123_OFFSET(CharacterFrameData, air_hit_action, 0x36);
TH123_OFFSET(CharacterFrameData, knockback_x, 0x3c);
TH123_OFFSET(CharacterFrameData, hit_sound, 0x44);
TH123_OFFSET(CharacterFrameData, hit_level, 0x48);
TH123_OFFSET(CharacterFrameData, combo_flags, 0x49);
TH123_OFFSET(CharacterFrameData, frame_flags, 0x4c);
TH123_OFFSET(CharacterFrameData, attack_flags, 0x50);
TH123_OFFSET(CharacterFrameData, pushbox, 0x54);
TH123_OFFSET(CharacterFrameData, hurtboxes, 0x58);
TH123_OFFSET(CharacterFrameData, hitboxes, 0x68);
TH123_OFFSET(CharacterFrameData, hit_edges, 0x78);
TH123_OFFSET(CharacterFrameData, anchor_x, 0x88);
TH123_OFFSET(CharacterFrameData, anchor_y, 0x8c);
TH123_OFFSET(CharacterFrameData, secondary_effect_x, 0x90);
TH123_OFFSET(CharacterFrameData, secondary_effect_y, 0x94);
TH123_OFFSET(CharacterFrameData, effect_x, 0x98);
TH123_OFFSET(CharacterFrameData, effect_y, 0x9c);
TH123_OFFSET(CharacterFrameData, unknown_a0, 0xa0);

// Character patterns carry two extra fields and have no virtual destructor.
class CharacterPatternData {
public:
    // The pattern loader supplies looping and sequence links after construction.
    CharacterPatternData() {
        frames.clear();
        action_lock = 0;
        move_lock = 0;
    }

    CharacterPatternData(const CharacterPatternData& other);
    ~CharacterPatternData();

    std::vector<CharacterFrameData> frames;
    short action_lock;
    short move_lock;
    bool loop;
    CharacterPatternData* previous;
    CharacterPatternData* next;
};

TH123_SIZE(CharacterPatternData, 0x20);
TH123_OFFSET(CharacterPatternData, frames, 0);
TH123_OFFSET(CharacterPatternData, action_lock, 0x10);
TH123_OFFSET(CharacterPatternData, move_lock, 0x12);
TH123_OFFSET(CharacterPatternData, loop, 0x14);
TH123_OFFSET(CharacterPatternData, previous, 0x18);
TH123_OFFSET(CharacterPatternData, next, 0x1c);

class Character;

class AttackObject : public AnimationObject {
public:
    enum Collision {
        kNoContact = 0,
        kHitContact = 1,
        kBlocked = 2,
        kParried = 3,
        kClashLost = 4,
        kClashCanceled = 5,
        kGrazed = 6,
        kArmoredHit = 7,
        kClashWon = 8,
        kObjectHit = 9
    };

    AttackObject();
    virtual ~AttackObject() throw();

    virtual void SetAction(short id);
    virtual void SetAction(short id, short index);
    virtual void SetSequence();
    virtual void SetSequence(short index);
    virtual bool NextSequence();
    virtual void PreviousSequence();
    virtual void SetFrame(short index);
    virtual bool NextFrame();
    virtual void PreviousFrame();
    virtual void InitializeAction() = 0;
    virtual void UpdateState() {}

    // Snapshot this tick's state, then place the boxes. Including any extra box,
    // both sets must fit within CollisionSnapshot::kMaxBoxes.
    void UpdateCollision();
    // Overlay the saved world-space collision boxes using the current camera.
    void DrawCollision();
    void LoadFrame();
    void PlayCharacterSound(unsigned int id);
    void ApplyDamage(int base_damage, int rate, short hits, bool scale);

    // Local corners may arrive in either order. The pivot is independent of them.
    void SetExtraBox(int x1, int y1, int x2, int y2,
                     short angle, short pivot_x, short pivot_y);

    // Join the source's collision group once, before the first contact.
    // The source must be alive and this object must not have a parent yet.
    void AttachCollision(AttackObject* source);

    // Register a hit across a parent and its children. CopyCollision transfers
    // the number of hits consumed, retaining each object's own starting limit.
    void RegisterCollision(int value);
    void CopyCollision(const AttackObject& source);
    void Reflect(const AttackObject& source);
    unsigned int FrameFlags(unsigned int mask);

    // Live damage previews use the current frame and health. The hit and block
    // calculations use the attack and target snapshots instead.
    float DamageScale();
    float SnapshotDamageScale();
    short Damage();
    short ChipDamage();

    // Use the first frame of an action as the stencil mask.
    void SetMask(short id);

    // Use separate input and output boxes. Mirroring a diagonal swaps both endpoints.
    void PlaceBox(const Box& local, Box& world);
    void PlaceDiagonal(const Box& local, Box& world);
    void RotateBox(const Box& box, short angle, short pivot_x, short pivot_y,
                   Box& diagonal, BoxEdges& edges);

    CharacterFrameData* attack_frame;
    CharacterPatternData* pattern;
    std::map<int, CharacterPatternData*>* patterns;
    ResourceHandle* sounds;
    // A reflected object keeps its original owner for skill and spell multipliers.
    Character* owner;
    Character* controller;
    Character* opponent;
    AttackObject* parent;
    std::list<AttackObject*> children;
    short hp;
    short max_hp;
    int accumulated_damage;
    char skill_index;
    int collision;
    char collision_limit;
    short hit_stop;
    float counter_damage_scale;
    float unknown_19c;
    char reflections;
    char unknown_1a1;
    short forced_counters;
    Vec2 knockback;
    char unknown_1ac;
    ExtraBox* extra_box; // Owned by this object.
    CollisionSnapshot snapshot;
};

TH123_SIZE(AttackObject, 0x34c);
TH123_OFFSET(AttackObject, sounds, 0x164);
TH123_OFFSET(AttackObject, attack_frame, 0x158);
TH123_OFFSET(AttackObject, pattern, 0x15c);
TH123_OFFSET(AttackObject, patterns, 0x160);
TH123_OFFSET(AttackObject, controller, 0x16c);
TH123_OFFSET(AttackObject, children, 0x178);
TH123_OFFSET(AttackObject, hp, 0x184);
TH123_OFFSET(AttackObject, accumulated_damage, 0x188);
TH123_OFFSET(AttackObject, collision, 0x190);
TH123_OFFSET(AttackObject, hit_stop, 0x196);
TH123_OFFSET(AttackObject, counter_damage_scale, 0x198);
TH123_OFFSET(AttackObject, forced_counters, 0x1a2);
TH123_OFFSET(AttackObject, knockback, 0x1a4);
TH123_OFFSET(AttackObject, extra_box, 0x1b0);
TH123_OFFSET(AttackObject, snapshot, 0x1b4);
