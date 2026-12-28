#include "battle/attack_object.h"
#include "battle/effect_object.h"
#include "battle/frame_style.h"

extern unsigned char g_StencilValue;

void SpriteMask::Begin() {
    // Reuse the stencil surface until there is no room for a fresh pair of values.
    if (g_StencilValue > 250) {
        g_StencilValue = 0;
        g_Renderer.SetStencil(kStencilClear, 0);
    }
    g_Renderer.SetStencil(kStencilEnable, 1);
    g_Renderer.SetStencil(kStencilWrite, g_StencilValue + 2);

    sprite.ResetTransform();
    sprite.ScaleX(direction);
    sprite.Scale(scale.x, scale.y, 1, direction * origin.x, origin.y, 0);
    sprite.Rotate(0, 0, rotation * direction, origin.x * direction, origin.y, 0);
    sprite.Translate(position.x - direction * origin.x, -position.y - origin.y, 0);
    g_Camera.Apply(sprite);
    sprite.Draw();

    g_Renderer.SetStencil(kStencilTest, g_StencilValue + 1);
}

void SpriteMask::End() {
    g_Renderer.SetStencil(kStencilEnable, 0);
    g_StencilValue += 2;
}

void AnimationObject::Render() {
    if (mask) {
        mask->Begin();
    }
    Transform();

    FrameData* data = frame_data;
    switch (data->type) {
    case FrameData::kDoubleSize:
        g_Renderer.SetBlendMode(kBlendAlpha);
        sprite.SetColor(color);
        break;
    case FrameData::kActualSize:
        g_Renderer.SetBlendMode(kBlendAlpha);
        sprite.SetColor(color);
        break;
    case FrameData::kStyled:
        g_Renderer.SetBlendMode(data->style->blend);
        sprite.SetColor(data->style->color);
        sprite.MultiplyColor(color);
        break;
    }

    Draw();
    if (mask) {
        mask->End();
    }
}

void AnimationObject::ApplyFrame() {
    int height = frame_data->height;
    int width = frame_data->width;
    int y = frame_data->y;
    int x = frame_data->x;
    TextureHandle texture = textures->at(frame_data->texture);
    sprite.SetTexture(texture, x, y, width, height, 0, 0);
    sprite.ResetTransform();
    switch (frame_data->type) {
    case FrameData::kDoubleSize:
        sprite.ScaleX(2);
        sprite.ScaleY(2);
        break;
    case FrameData::kStyled: {
        FrameData* data = frame_data;
        sprite.Scale(data->style->scale.x, data->style->scale.y, 1, frame_data->origin_x,
                     frame_data->origin_y, 0);
        sprite.Rotate(data->style->rotation.x, data->style->rotation.y, data->style->rotation.z,
                      frame_data->origin_x, frame_data->origin_y, 0);
        break;
    }
    }
    sprite.CommitTransform();
}

void AttackObject::SetMask(short id) {
    if (mask) {
        delete mask;
    }
    mask = new SpriteMask;
    CharacterFrameData& data = patterns->find(id)->second->frames[0];
    int height = data.height;
    int width = data.width;
    int y = data.y;
    int x = data.x;
    TextureHandle texture = textures->at(data.texture);
    mask->sprite.SetTexture(texture, x, y, width, height, 0, 0);
    mask->origin.x = data.origin_x;
    mask->origin.y = data.origin_y;
    mask->scale.x = mask->scale.y = 1.0f;
    mask->rotation = 0;
}

void AnimationObject::SetRect(float x, float y, float width, float height) {
    sprite.SetRect(x, y, width, height, -static_cast<float>(frame_data->x),
                   -static_cast<float>(frame_data->y));
}

void AnimationObject::SetUV(float x, float y) {
    sprite.SetUV(x, y);
}

void AnimationObject::Draw() {
    const EffectColor& effect = mode_color;
    switch (render_mode) {
    case kNormal:
        sprite.Draw();
        break;
    case kGrayscale:
        sprite.DrawGrayscale(0.299f, 0.587f, 0.114f);
        break;
    case kTint:
        sprite.DrawTint(effect.alpha / 255.0f, effect.red / 255.0f, effect.green / 255.0f,
                        effect.blue / 255.0f);
        break;
    case kColor:
        sprite.DrawColor(effect.red / 255.0f, effect.green / 255.0f, effect.blue / 255.0f);
        break;
    }
}

void EffectObjectBase::RenderLayer(char requested_layer) {
    if (requested_layer == layer) {
        AnimationObject::Render();
    }
}

void SystemEffectObjectBase::Render() {
    g_Renderer.SetFilterMode(kFilterLinear);
    sprite.ResetTransform();
    sprite.ScaleX(scale.x, center.x);
    sprite.ScaleY(scale.y, center.y);
    sprite.Rotate(rotation.x, rotation.y, rotation.z,
                  center.x, center.y, 0);
    sprite.Translate(position.x, position.y, 0);
    sprite.SetColor(color);
    sprite.Draw();
    g_Renderer.SetFilterMode(kFilterPoint);
}
