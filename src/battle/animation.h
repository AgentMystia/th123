#pragma once

#include "battle/effect_sprite.h"
#include "battle/environment.h"
#include "battle/frame_style.h"

#include <vector>

class EffectObjectBase;

class FrameData {
public:
    enum Type { kDoubleSize, kActualSize, kStyled };

    FrameData();
    virtual ~FrameData() {
        if (style)
            delete style;
    }

    short origin_x;
    short origin_y;
    short duration;
    short texture;
    short x;
    short y;
    short width;
    short height;
    char type;
    // Null for ordinary frames. The frame owns this pointer after loading.
    FrameStyle* style;
};

TH123_SIZE(FrameData, 0x1c);
TH123_OFFSET(FrameData, duration, 0x08);
TH123_OFFSET(FrameData, style, 0x18);

// AnimationObject and SystemEffectObjectBase share the same movable sprite.
class AnimationObjectBase {
public:
    AnimationObjectBase();

    // Reset the drawing parameters while keeping the motion and facing direction.
    void Reset();
    void SetVelocity(float degrees, float magnitude);
    int RandomBetween(int low, int high);

    CEffectSprite sprite;
    Vec2 position;
    Vec2 speed;
    Vec2 gravity;
    char direction;
    Vec2 center;
    union {
        unsigned long color;
        EffectColor channels;
    };
    EffectRenderMode render_mode;
    EffectColor mode_color;
    Vec2 scale;
    Vec3 rotation;
};

TH123_SIZE(AnimationObjectBase, 0x12c);
TH123_OFFSET(AnimationObjectBase, position, 0xe8);
TH123_OFFSET(AnimationObjectBase, direction, 0x100);
TH123_OFFSET(AnimationObjectBase, color, 0x10c);
TH123_OFFSET(AnimationObjectBase, scale, 0x118);

class AnimationObject : public AnimationObjectBase, public Environment {
public:
    AnimationObject() throw();
    virtual ~AnimationObject();

    // The pattern table must contain the action. An action starts at frame zero
    // of the selected sequence, or at the first sequence when no index is given.
    virtual void SetAction(short id);
    virtual void SetAction(short id, short index);
    virtual void SetSequence() = 0;
    virtual void SetSequence(short index) = 0;
    virtual bool NextSequence() = 0;
    virtual void PreviousSequence() = 0;
    virtual void SetFrame(short index) = 0;
    virtual bool NextFrame() = 0;
    virtual void PreviousFrame() = 0;
    virtual void Update() = 0;
    virtual void Render();
    virtual void RenderShadow();
    virtual void Transform();
    virtual void Draw();

    // Advance by one tick. True means that the last sequence wrapped to the first.
    bool Advance();
    void PlayCommonSound(unsigned int id);
    void ShakeCamera(float amplitude);
    EffectObjectBase* CreateEffect(short id, float x, float y, char direction, char layer);

    // Return +1 at the left wall and -1 at the right, pointing back into play.
    char WallDirection();
    bool StepBlocked(float dx);
    float GroundHeight(float x);
    float GroundHeight();
    bool OnGround();

    void ApplyFrame();
    void ClearMask();
    void SetRect(float x, float y, float width, float height);
    void SetUV(float x, float y);

    std::vector<TextureHandle>* textures;
    bool screen_space;
    bool shadow;
    float shadow_offset;
    short action;
    short sequence;
    short frame;
    short frame_time;
    int sequence_time;
    short frame_count;
    short unknown_14a;
    short duration;
    FrameData* frame_data;
    SpriteMask* mask;
};

TH123_SIZE(AnimationObject, 0x158);
TH123_OFFSET(AnimationObject, sprite, 0x04);
TH123_OFFSET(AnimationObject, textures, 0x130);
TH123_OFFSET(AnimationObject, action, 0x13c);
TH123_OFFSET(AnimationObject, sequence_time, 0x144);
TH123_OFFSET(AnimationObject, frame_data, 0x150);
TH123_OFFSET(AnimationObject, mask, 0x154);
