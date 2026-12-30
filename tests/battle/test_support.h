#pragma once

#include "background/manager.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "battle/practice.h"
#include "battle/screen_fade.h"
#include "battle/weather.h"
#include "core/sound.h"
#include "battle/frame_style.h"
#include "core/math.h"
#include "core/random.h"
#include "input/font.h"
#include "sound/manager.h"

#include <assert.h>
#include <string.h>

// Record the requests sent to the graphics layer. The test does not need a D3D device.
namespace {

struct StencilCall {
    StencilMode mode;
    unsigned char value;
};

struct Capture {
    StencilCall stencil[8];
    int stencil_count;
    int draws;
    int uv_updates;
    float uv_x;
    float uv_y;
    bool record_tint;
    int tints;
    float tint[4];
    bool record_trail;
    int samples;
    unsigned int sample_texture[16];
    unsigned long sample_color[16];
    BlendMode sample_blend[16];
    int commits;
    int stage;
    int fade_frames;
    bool async_stage;
    int releases;
    int banners_released;
    int sky_patterns;
    int skies_loaded;
    int skies_released;
    int skies_bound;
    int spell_backgrounds;
    int spell_requests;
    bool story_deck;
    int sounds_released;
    int sound_count;
    unsigned int sound;
    bool record_sky;
    int sky_calls;
    unsigned long sky_color;
    unsigned long rect_color;
    int rectangles;
    FilterMode filter;
    DWORD address_v;
    BlendMode blend;
    unsigned long multiplier;
    float scale_x;
    float scale_y;
    float rotation_z;
    float pivot_x;
    float pivot_y;
    int translations;
    float positions_x[3];
    float positions_y[3];
    int shadows;
    float shadow_y;
    float translate_x;
    float translate_y;
    int x;
    int y;
    int width;
    int height;
    int origin_x;
    int origin_y;
};

Capture capture;

} // namespace

CRenderer g_Renderer;
Camera g_Camera;
ScreenFade g_ScreenFade;
BackgroundManager* g_BackgroundManager;
WeatherManager* g_WeatherManager;
std::map<int, int> g_WeatherEffects;
unsigned char g_StageId;
int g_VisibleWeather;
float g_GroundHeight[kStageWidth];
unsigned char g_StencilValue;

std::vector<TextureHandle> g_CommonCharacterTextures;
std::map<int, CharacterPatternData*> g_CommonCharacterPatterns;
CTextureManager g_TextureManager;
SoundManager g_SoundManager;
CInfoManagerBase* g_InfoManager;
IEffectManager* g_EffectManager;
CardMap g_SystemCards;
CardTextures g_SystemCardTextures;
CFont g_CardFont;
unsigned int g_CardWidth = 64;
unsigned int g_CardHeight = 96;
TextureHandle g_CardBannerTexture(333);
PracticeSettings* g_PracticeSettings;
int g_WeatherId;
short g_WeatherTimer;
int g_ForecastId;
int g_Difficulty;
unsigned int g_BattleFrame;

CDSBuffer::CDSBuffer() : buffer(0), size(0) {}
CDSBuffer::~CDSBuffer() {}
bool CDSBuffer::Create(WAVEFORMATEX*, DWORD) { return false; }
CDS3DBuffer::CDS3DBuffer() : spatial(0) {}
CDS3DBuffer::~CDS3DBuffer() {}
bool CDS3DBuffer::Create(WAVEFORMATEX*, DWORD) { return false; }

bool SoundManager::Release(ResourceHandle id) {
    if (id) {
        ++capture.sounds_released;
        return true;
    }
    return false;
}

CFont::CFont() {}
CFont::~CFont() {}
void CFont::SetStyle(const FontStyle& config) {
    style = config;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    if (!strcmp(path, "data/character/sample/face/face000.bmp")) {
        assert(width && height);
        *width = 144;
        *height = 192;
        return TextureHandle(222);
    }
    if (!strncmp(path, "data/character/sample/back/", 27)) {
        assert(!width && !height);
        char expected[64];
        wsprintfA(expected, "data/character/sample/back/spell%03d.bmp", capture.spell_requests);
        assert(!strcmp(path, expected));
        return TextureHandle(capture.spell_requests++ < capture.spell_backgrounds ? 222 : 0);
    }
    if (!strncmp(path, "data/weather/", 13)) {
        char expected[64];
        wsprintfA(expected, "data/weather/%02d.bmp", capture.skies_loaded);
        assert(!strcmp(path, expected));
        assert(width && height);
        *width = 641;
        *height = 480;
        return TextureHandle(500 + capture.skies_loaded++);
    }
    if (strcmp(path, "data/number/0000.bmp") == 0) {
        assert(!width && !height);
        return TextureHandle(222);
    }
    if (strcmp(path, "data/character/utsuho/backA000.bmp") == 0) {
        assert(!width && !height);
        return TextureHandle(222);
    }
    if (strcmp(path, "data/battle/cardbar.bmp") == 0) {
        assert(!width && !height);
        return TextureHandle(333);
    }
    assert(strcmp(path, "data/stand/cutin/sample.bmp") == 0);
    *width = 321;
    *height = 256;
    return TextureHandle(222);
}

bool CTextureManager::Release(TextureHandle texture) {
    if (!texture) {
        return false;
    }
    if (texture >= 500 && texture < 522) {
        assert(texture == 500U + capture.skies_released);
        ++capture.skies_released;
        return true;
    }
    if (texture == 333) {
        ++capture.banners_released;
        return true;
    }
    assert(texture == 222);
    ++capture.releases;
    return true;
}

void CTextureManager::GetSize(TextureHandle handle, unsigned int* width, unsigned int* height) {
    assert(handle == g_CardBannerTexture);
    *width = 290;
    *height = 40;
}

void CSprite::SetTexture(TextureHandle handle, int x, int y, int width, int height) {
    memset(vertices, 0, sizeof(vertices));
    this->width = static_cast<float>(width);
    this->height = static_cast<float>(height);
    SetOrigin(0, 0);
    SetScale(1, 1);
    transform.rotation = 0;
    texture = handle;
    capture.x = x;
    capture.y = y;
    capture.width = width;
    capture.height = height;
}

void CSprite::SetTexture(TextureHandle handle, int x, int y, int width, int height,
                         int origin_x, int origin_y) {
    SetTexture(handle, x, y, width, height);
    capture.origin_x = origin_x;
    capture.origin_y = origin_y;
}

void CSprite::Draw(float x, float y) {
    capture.translate_x = x;
    capture.translate_y = y;
    ++capture.draws;
}

void CSprite::Draw(float, float, float, float) {
    assert(false);
}

void CSprite::DrawWorld(float, float) {
    assert(false);
}

void PlaySystemSound(unsigned int id) {
    capture.sound = id;
    ++capture.sound_count;
}

static void SetCard(CardMap& definitions, int id, char type, unsigned short cost) {
    CardDefinition& card = definitions[id];
    card.name = "sample";
    card.type = type;
    card.cost = cost;
    card.image = id;
    card.text = 500;
    card.text_y = 12;
}

static void SetCard(CardCatalog& catalog, int id, char type, unsigned short cost) {
    SetCard(catalog.definitions, id, type, cost);
}

// Exercise both load paths without opening game assets or creating textures.
void CardReader::ReadDeck(const char* name, const char* path, CardTextures* pool,
                          CardMap* map, const CardDeck& deck) {
    capture.story_deck = !strcmp(path, "data/csv/sample/storySpell.csv");
    assert(!strcmp(name, "sample"));
    assert(capture.story_deck || !strcmp(path, "data/csv/sample/spellcard.csv"));
    assert(pool && map);
    pool->push_back(222);
    for (CardDeck::const_iterator it = deck.begin(); it != deck.end(); ++it) {
        SetCard(*map, *it, CardDefinition::kSkill, 2);
    }
}

void CardReader::ReadAll(const char* name, const char* path, CardTextures* pool, CardMap* map) {
    if (strcmp(name, "common") == 0) {
        assert(strcmp(path, "data/csv/common/spellcard.csv") == 0);
        assert(pool == &g_SystemCardTextures && map == &g_SystemCards);
        pool->push_back(222);
        SetCard(*map, 1, 0, 1);
        return;
    }
    assert(strcmp(name, "sample") == 0 && strcmp(path, "data/csv/sample/storySpell.csv") == 0);
    assert(map);
    if (pool) {
        pool->push_back(222);
    }
    SetCard(*map, 203, 2, 3);
}

// Free ends each object's lifetime. In these tests the manager base has
// already returned every slot when pool storage is reclaimed.
template <class T>
CHandleManagerEx<T>::~CHandleManagerEx() {
    for (unsigned int i = 0; i < entries.size(); ++i) {
        assert(!generations[i]);
        ::operator delete(entries[i]);
    }
}

template CHandleManagerEx<CSelectObject>::~CHandleManagerEx();
template CHandleManagerEx<WeatherEffectObject>::~CHandleManagerEx();
template CHandleManagerEx<InfoEffectObject>::~CHandleManagerEx();
template CHandleManagerEx<EffectObject>::~CHandleManagerEx();

#ifndef TH123_TEST_REAL_EFFECT_PATTERNS
template <> void CEffectManager<CSelectObject>::LoadPatterns(const char* path) {
    assert(strcmp(path, "sample") == 0);
    textures.push_back(222);
}
template <> void CEffectManager<EffectObject>::LoadPatterns(const char* path) {
    assert(!strcmp(path, "data/effect/effect.pat"));
    textures.push_back(222);
}
template <> void CEffectManager<WeatherEffectObject>::LoadPatterns(const char* path) {
    assert(!strcmp(path, "data/weather/effect/effect.pat"));
    ++capture.sky_patterns;
    textures.push_back(222);
}
template <> void CEffectManager<InfoEffectObject>::LoadPatterns(const char* path) {
    assert(strcmp(path, "data/infoEffect/effect.pat") == 0);
}
#endif

// Only the full HUD fixture supplies the battle manager and mode accessors.
#ifndef TH123_TEST_REAL_HUD
void InfoEffectObject::Update() {}
#endif
void WeatherEffectObject::Update() {}
void WeatherEffectObject::InitializeAction() {}

BackgroundManager::BackgroundManager() {}
BackgroundManager::~BackgroundManager() {}
CBaseEffect::CBaseEffect() : effect(0) {}
CBaseEffect::~CBaseEffect() {}
void CBaseEffect::OnDeviceLost() {}
void CBaseEffect::OnDeviceReset() {}

void BackgroundManager::ChangeStage(int stage, int fade_frames, bool asynchronous) {
    capture.stage = stage;
    capture.fade_frames = fade_frames;
    capture.async_stage = asynchronous;
    g_StageId = static_cast<unsigned char>(stage);
}

// Stand-ins for the character methods which have not been reconstructed.
// Synthetic fighters in the tests have no profile or file dependencies.
Character::Character() {
    objects = 0;
    patterns = new std::map<int, CharacterPatternData*>;
    textures = new std::vector<TextureHandle>;
    sounds = new ResourceHandle[kSoundCount];
}
CharacterEx::CharacterEx() {}
#ifndef TH123_TEST_CHARACTER_STATE
void CharacterEx::UpdateState() {}
bool CharacterEx::HandleEvent(int id) {
    return HandleCustomEvent(id);
}
#endif

void CRenderer::OnDeviceLost() {}
void CRenderer::OnDeviceReset() {}
void CRenderer::SetFilterMode(FilterMode mode) {
    capture.filter = mode;
}

void CRenderer::SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD value) {
    assert(!sampler && state == D3DSAMP_ADDRESSV);
    capture.address_v = value;
}

#ifndef TH123_TEST_COLLISION_RENDER
void CRenderer::DrawRect(float x, float y, float right, float bottom, D3DCOLOR color, bool filled) {
    assert(x == 0 && y == 0 && right == 640 && bottom == 480 && filled);
    ++capture.rectangles;
    capture.rect_color = color;
}
#endif

void CRenderer::SetBlendMode(BlendMode mode) {
    capture.blend = mode;
}

void CRenderer::SetStencil(StencilMode mode, unsigned char value) {
    assert(capture.stencil_count < 8);
    StencilCall& call = capture.stencil[capture.stencil_count++];
    call.mode = mode;
    call.value = value;
}

void CSpriteBase::SetColors(const unsigned long*) {
    assert(false);
}

void CSpriteBase::MultiplyColor(unsigned long color) {
    capture.multiplier = color;
}

void CSpriteEx::SetTexture(TextureHandle handle, int x, int y, int width, int height,
                           int origin_x, int origin_y) {
    if (handle >= 500 && handle < 522) {
        assert(handle == 500U + capture.skies_bound);
        assert(!x && !y && width == 641 && height == 480);
        assert(origin_x == 320 && origin_y == 480);
        ++capture.skies_bound;
    } else {
        assert(origin_x == 0 && origin_y == 0);
    }
    texture = handle;
    capture.x = x;
    capture.y = y;
    capture.width = width;
    capture.height = height;
}

void CSpriteEx::SetRect(float, float, float, float, float origin_x, float origin_y) {
    assert(origin_x == -7 && origin_y == -9);
}

void CSpriteEx::SetUV(float x, float y) {
    ++capture.uv_updates;
    capture.uv_x = x;
    capture.uv_y = y;
}

void CSpriteEx::ResetTransform() {
    capture.translations = 0;
}

void CSpriteEx::CommitTransform() {
    ++capture.commits;
}

void CSpriteEx::Translate(float x, float y, float z) {
    if (capture.translations < 3) {
        capture.positions_x[capture.translations] = x;
        capture.positions_y[capture.translations] = y;
    }
    ++capture.translations;
    capture.translate_x = x;
    capture.translate_y = y;
    assert(z == 0);
}

void CSpriteEx::ScaleX(float x) {
    capture.scale_x = x;
}

void CSpriteEx::ScaleY(float y) {
    capture.scale_y = y;
}

void CSpriteEx::ScaleX(float x, float) {
    capture.scale_x = x;
}

void CSpriteEx::ScaleY(float y, float) {
    capture.scale_y = y;
}

void CSpriteEx::ScaleZ(float z) {
    assert(z == 3);
}

void CSpriteEx::ScaleZ(float z, float) {
    assert(z == 1);
}

void CSpriteEx::Rotate(float, float, float z, float x, float y, float) {
    capture.pivot_x = x;
    capture.pivot_y = y;
    capture.rotation_z = z;
}

void CSpriteEx::Draw() {
    ++capture.draws;
    if (capture.record_sky) {
        assert(capture.filter == kFilterLinear);
        assert(capture.address_v == D3DTADDRESS_CLAMP);
        ++capture.sky_calls;
        capture.sky_color = vertices[0].color;
    }
    if (capture.record_trail) {
        assert(capture.samples < 16);
        int i = capture.samples++;
        capture.sample_texture[i] = texture;
        capture.sample_color[i] = vertices[0].color;
        capture.sample_blend[i] = capture.blend;
        for (int j = 1; j < 4; ++j) {
            assert(vertices[j].color == vertices[0].color);
        }
    }
}

void CEffectSprite::DrawGrayscale(float, float, float) {
    assert(false);
}

void CEffectSprite::DrawTint(float alpha, float red, float green, float blue) {
    assert(capture.record_tint);
    ++capture.tints;
    capture.tint[0] = alpha;
    capture.tint[1] = red;
    capture.tint[2] = green;
    capture.tint[3] = blue;
}

void CEffectSprite::DrawColor(float, float, float) {
    assert(false);
}

void BackgroundManager::TransformShadow(CEffectSprite&) {
    ++capture.shadows;
    capture.shadow_y = capture.translate_y;
}

// These constructors supply synthetic frames. In particular the original
// character frame constructor clears memory across the vptr and the three vectors.
// Construct their C++ test equivalents normally and initialize only scalar state.
#ifndef TH123_TEST_REAL_EFFECT_PATTERNS
FrameData::FrameData()
    : origin_x(0), origin_y(0), duration(0), texture(0), x(0), y(0), width(0), height(0),
      type(kDoubleSize), style(0) {}
#endif

CharacterFrameData::CharacterFrameData()
    : damage(0), rate(0), chip_damage(0), spirit_damage(0), recovery_delay(0), stagger_damage(0),
      limit(0), attacker_hit_stop(0), defender_hit_stop(0), attacker_block_stop(0),
      defender_block_stop(0), hit_card_gain(0), block_card_gain(0), air_hit_action(0),
      ground_hit_action(0), knockback_x(0), knockback_y(0), hit_sound(0), hit_effect(0),
      hit_level(0), combo_flags(0), frame_flags(0), attack_flags(0), pushbox(0), anchor_x(0),
      anchor_y(0), secondary_effect_x(0), secondary_effect_y(0),
      effect_x(0), effect_y(0) {
    unknown_a0[0] = unknown_a0[1] = unknown_a0[2] = 0;
}

namespace {

class Hit : public AttackObject {
public:
    Hit() : starts(0) {}

    virtual void Update() {}
    virtual void InitializeAction() {
        assert(attack_frame == frame_data);
        assert(frame == 0 && frame_time == 0 && sequence_time == 0);
        ++starts;
    }

    int starts;
};

} // namespace
