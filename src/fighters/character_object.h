#pragma once

#include "battle/attack_object.h"
#include "battle/effect_object.h"

class ObjectTrail;

class CharacterObject : public CObjectBase, public AttackObject {
public:
    CharacterObject();
    virtual ~CharacterObject();

    // While time is stopped this object may still run if the action allows it.
    void Tick();
    void DrawLayer(char layer);
    void ReplaceOpponent(Character* previous, Character* next);

    ObjectTrail* trail;
    char layer;
    float* parameters;
    short ignore_time_stop;
    short unknown_362;
    // Original sources remain recorded even if the object changes sides.
    Character* source;
    CharacterObject* source_object;
    // The active action interprets these slots. Setup clears all five
    // values in each array before processing the spawn parameters.
    short action_data[5];
    float action_values[5];
    float transformed_angle;
    float transformed_length;
    short graze_count;
    short cancel_count;
};

TH123_SIZE(CharacterObject, 0x398);
TH123_OFFSET(CharacterObject, lifetime, 0x34c);
TH123_OFFSET(CharacterObject, trail, 0x354);
TH123_OFFSET(CharacterObject, layer, 0x358);
TH123_OFFSET(CharacterObject, parameters, 0x35c);
TH123_OFFSET(CharacterObject, source, 0x364);
TH123_OFFSET(CharacterObject, source_object, 0x368);
TH123_OFFSET(CharacterObject, action_data, 0x36c);
TH123_OFFSET(CharacterObject, action_values, 0x378);
TH123_OFFSET(CharacterObject, transformed_angle, 0x38c);
TH123_OFFSET(CharacterObject, transformed_length, 0x390);
TH123_OFFSET(CharacterObject, graze_count, 0x394);
TH123_OFFSET(CharacterObject, cancel_count, 0x396);

class CharacterObjectExBase : public CharacterObject {
public:
    virtual ~CharacterObjectExBase() {}
    virtual CharacterObject* Spawn(short action, float x, float y, char direction, char layer,
                                   const float* parameters, int count) = 0;
    virtual CharacterObject* SpawnChild(short action, float x, float y, char direction, char layer,
                                        const float* parameters, int count) = 0;

    // Angles are in degrees. Store the heading and length after nonuniform
    // scaling and a clockwise rotation in transformed_angle and transformed_length.
    void TransformPolar(float angle, float length, float rotation, float scale_x, float scale_y);
    void SetHue(int hue);
    // The action and frame must exist. Its texture must outlive the trail.
    void SetTrail(short id, float half_width, int length, int subdivisions, BlendMode mode);
    void SetTrail(short id, short frame, float half_width, int length, int subdivisions,
                  BlendMode mode);
    void ClearTrail();
    // Apply white with the given opacity to the active strip, if any.
    void SetTrailAlpha(unsigned char alpha);
    void UpdateParticles();
    void InitializeParticles();
    // Steer parameters[0] toward the opponent, adjusting by at most step degrees.
    void TurnTowardOpponent(float offset, float step, float height);
    // A positive limit leaves the final collision pending for the action script.
    bool CheckGraze(int limit);
    bool CheckCancel(int limit);
    bool SpawnOnHit(int mode, int sparks, int smoke);
    void FollowSource(int offset_x, int offset_y);
    bool IsLanding();
    void InitializeCommonAction();
    void UpdateCommonAction();
};

template <class Fighter, class Object>
class CharacterObjectEx : public CharacterObjectExBase {
public:
    CharacterObjectEx() {
        linked_parent = 0;
    }
    virtual ~CharacterObjectEx();
    virtual CharacterObject* Spawn(short action, float x, float y, char direction, char layer,
                                   const float* parameters, int count);
    virtual CharacterObject* SpawnChild(short action, float x, float y, char direction, char layer,
                                        const float* parameters, int count);
    void Attach(Object* parent);

    // Spawning always uses the original pool but inherits the current controller.
    Fighter* fighter;
    // Only this link is cleared when a parent disappears. A source pointer
    // cannot be used to establish whether that parent is still alive.
    Object* linked_parent;
    std::list<Object*> linked_children;
};
