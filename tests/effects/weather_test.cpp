#include "background/manager.h"
#include "battle/attack_object.h"
#include "core/math.h"
#include "core/random.h"
#include "core/sound.h"
#include "effects/stage_weather.h"
#include "../graphics/test_device.h"
#include "weather_support.h"

#include <assert.h>
#include <math.h>

CTextureManager g_TextureManager;
CRenderer g_Renderer;
unsigned char g_StageId;
WeatherManager* g_WeatherManager;

void CTextureManager::GetSize(TextureHandle, unsigned int*, unsigned int*) {
    assert(false);
}

void CTextureManager::Bind(TextureHandle, unsigned int) {
    assert(false);
}

// Weather updates can advance time, but these tests supply no frame or texture data.
void AnimationObject::Render() { assert(false); }
void AnimationObject::RenderShadow() { assert(false); }
void AnimationObject::Transform() { assert(false); }
void AnimationObject::Draw() { assert(false); }
void EffectObjectBase::SetSequence() { assert(false); }
void EffectObjectBase::SetSequence(short) { assert(false); }
bool EffectObjectBase::NextSequence() { assert(false); return false; }
void EffectObjectBase::PreviousSequence() { assert(false); }
void EffectObjectBase::SetFrame(short) { assert(false); }
bool EffectObjectBase::NextFrame() { assert(false); return false; }
void EffectObjectBase::PreviousFrame() { assert(false); }
static int g_UvChanges;
static Vec2 g_LastUV;

void AnimationObject::SetUV(float u, float v) {
    g_LastUV.x = u;
    g_LastUV.y = v;
    ++g_UvChanges;
}

// The animation translation unit emits vtables for these other object types.
void InfoEffectObject::Update() { assert(false); }
void InfoEffectObject::Transform() { assert(false); }
void InfoEffectObject::InitializeAction() { assert(false); }
void CSelectObject::Update() { assert(false); }
void CSelectObject::Transform() { assert(false); }
void CSelectObject::InitializeAction() { assert(false); }
void AttackObject::SetAction(short) { assert(false); }
void AttackObject::SetAction(short, short) { assert(false); }
void AttackObject::SetSequence() { assert(false); }
void AttackObject::SetSequence(short) { assert(false); }
bool AttackObject::NextSequence() { assert(false); return false; }
void AttackObject::PreviousSequence() { assert(false); }
void AttackObject::SetFrame(short) { assert(false); }
bool AttackObject::NextFrame() { assert(false); return false; }
void AttackObject::PreviousFrame() { assert(false); }

struct Spawn {
    short id;
    float x;
    float y;
    char direction;
    char layer;
};

static unsigned int g_LastSound;
static int g_SoundCount;

void PlaySystemSound(unsigned int id) {
    g_LastSound = id;
    ++g_SoundCount;
}

static Spawn g_Spawns[8];
static Spawn g_LastSpawn;
static int g_SpawnCount;

void WeatherManager::CreateEffect(short id, float x, float y, char direction, char layer) {
    assert(this == g_WeatherManager);
    Spawn spawn = {id, x, y, direction, layer};
    g_LastSpawn = spawn;
    assert(g_SpawnCount < 8);
    g_Spawns[g_SpawnCount++] = spawn;
}

static bool Near(float a, float b) {
    return fabsf(a - b) < 0.0001f;
}

static void TestMotion() {
    WeatherEffectObject object;
    object.action = 41;
    SeedRandom(112);
    float angle = 80.0f - RandomRange(25);
    SeedRandom(112);
    object.InitializeAction();
    assert(object.rotation.z == angle);
    assert(Near(object.speed.x, Cos(angle) * 60.0f));
    assert(Near(object.speed.y, -Sin(angle) * 60.0f));

    object.action = 71;
    SeedRandom(91);
    float vx = RandomRange(40) * 0.1f - 2.0f;
    float vy = -2.0f - RandomRange(150) * 0.01f;
    float scale = RandomRange(75) * 0.01f + 0.25f;
    SeedRandom(91);
    object.InitializeAction();
    assert(object.channels.alpha == 0 && object.state == 0);
    assert(Near(object.speed.x, vx) && Near(object.speed.y, vy));
    assert(Near(object.scale.x, scale) && object.scale.x == object.scale.y);
}

static void TestInitialState() {
    WeatherEffectObject object;
    object.action = 151;
    g_StageWeather = 19;
    object.InitializeAction();
    assert(object.initial_weather == 19 && object.channels.alpha == 0);
    assert(object.scale.y == 2.0f);
    object.action = 61;
    object.state = 1;
    object.phase = 3;
    object.position.y = 480;
    object.InitializeAction();
    assert(object.rotation.z == 180 && object.initial_weather == 0);
    assert(object.state == 0 && object.phase == 0.0f);

    const short limit_actions[] = {1, 211};
    for (int i = 0; i < 2; ++i) {
        object.action = limit_actions[i];
        object.Reset();
        object.InitializeAction();
        assert(object.channels.alpha == 0 && object.rotation.z == 10.0f);
    }

    object.action = 212;
    object.channels.alpha = 67;
    object.phase = 9;
    object.InitializeAction();
    assert(object.phase == 0 && object.channels.alpha == 67);
}

static void Begin(WeatherEffectObject& object, int action, int weather) {
    object.Reset();
    object.lifetime = 1;
    object.action = action;
    object.sequence_time = object.frame_time = object.frame = 0;
    object.position.x = object.position.y = 0;
    object.direction = 1;
    object.duration = 1000;
    g_StageId = 0;
    g_StageWeather = weather;
    object.InitializeAction();
}

static void TestRayAndFade() {
    WeatherEffectObject object;
    Begin(object, 1, 0);
    object.sequence_time = 90;
    object.Update();
    assert(object.channels.alpha == 255 && object.position.x == -1);
    assert(object.sequence_time == 91 && object.lifetime == 1);
    object.sequence_time = 179;
    object.Update();
    assert(!object.lifetime && object.sequence_time == 180);

    // Area 1 suppresses this layer. Once fading starts, a subsequent stage
    // change does not cancel it. Landing on zero alpha does not expire it yet.
    Begin(object, 5, 0);
    object.channels.alpha = 40;
    g_StageId = 4;
    object.Update();
    assert(object.state == 1 && object.channels.alpha == 20);
    g_StageId = 0;
    object.Update();
    assert(object.channels.alpha == 0 && object.lifetime == 1);
    object.Update();
    assert(!object.lifetime && object.sequence_time == 2);
}

static void TestDrops() {
    WeatherEffectObject object;
    Begin(object, 41, 4);
    object.speed.x = 10;
    object.speed.y = -20;
    object.position.y = -80;
    object.frame_time = 12;
    SeedRandom(35);
    unsigned int sample = RandomU32();
    SeedRandom(35);
    object.Update();
    assert(RandomU32() == sample);
    assert(object.frame == 1 && !object.frame_time && !object.sequence_time);
    assert(object.position.y == -80 && object.speed.x == 5 && Near(object.speed.y, 3));
    object.Update();
    assert(Near(object.speed.y, 2.25f) && Near(object.position.y, -77.75f));
    assert(object.sequence_time == 1 && object.channels.alpha == 245);

    // The foreground drop hits a higher floor. Above that floor, the chance
    // of bouncing starts strictly below y=50 and consumes one random sample.
    Begin(object, 42, 4);
    object.speed.x = 10;
    object.speed.y = -5;
    object.position.y = 50;
    SeedRandom(35);
    object.Update();
    assert(object.position.y == 45 && object.frame == 0);
    assert(RandomU32() == sample);
    SeedRandom(35);
    bool contact = RandomRange(100) <= 30;
    sample = RandomU32();
    SeedRandom(35);
    object.Update();
    assert(RandomU32() == sample && object.frame == (contact ? 1 : 0));
    assert(object.position.y == (contact ? 45 : 40));
}

static void TestScrollAndSky() {
    WeatherEffectObject object;
    Begin(object, 61, 6);
    object.Update();
    assert(g_UvChanges == 1 && g_LastUV.x == 0.25f && g_LastUV.y == 0);
    assert(object.sequence_time == 1 && object.channels.alpha == 3);
    Begin(object, 131, 12);
    object.Update();
    assert(g_UvChanges == 2 && g_LastUV.x == -0.5f && g_LastUV.y == 0);
    assert(object.sequence_time == 0 && object.channels.alpha == 3);

    Begin(object, 151, 10);
    g_StageId = 5;
    object.Update();
    assert(object.state == 0 && object.channels.alpha == 3);
    g_StageWeather = 19;
    object.Update();
    assert(object.state == 1 && !object.lifetime);
}

static void ResetSpawns() {
    g_SpawnCount = 0;
    g_SoundCount = 0;
}

static void TestWeatherSchedule() {
    ResetSpawns();
    g_StageId = 0;
    g_StageWeather = 21;
    g_StageWeatherFrame = 96;
    SeedRandom(105);
    float x = float(RandomRange(1280));
    SeedRandom(105);
    UpdateStageWeather(0);
    assert(g_StageWeather == 0 && g_StageWeatherFrame == 0);
    assert(g_SpawnCount == 2 && g_Spawns[0].id == 5);
    assert(g_LastSpawn.id == 1 && g_LastSpawn.x == x && g_LastSpawn.y == 900);
    for (unsigned int frame = 1; frame <= 180; ++frame) {
        ResetSpawns();
        UpdateStageWeather(0);
        assert(g_StageWeatherFrame == frame);
        if (frame % 45 == 0) {
            assert(g_SpawnCount == 1 && g_LastSpawn.id == 1 + (frame / 45) % 4);
        } else {
            assert(g_SpawnCount == 0);
        }
        assert(!g_SoundCount);
    }
    ResetSpawns();
    g_StageId = 5;
    UpdateStageWeather(4);
    assert(!g_SoundCount && g_SpawnCount == 2);
    assert(g_Spawns[0].id == 151 && g_Spawns[0].layer == -2);
    assert(g_LastSpawn.id == 152 && g_LastSpawn.direction == 1);
    assert(g_WeatherManager->tint.x == -0.5f && g_WeatherManager->tint.y == -0.5f);
    assert(g_WeatherManager->tint.z == 0);
    g_StageWeatherFrame = 44;
    UpdateStageWeather(4);
    assert(g_SpawnCount == 3 && g_LastSpawn.id == 153 && g_LastSpawn.direction == -1);
}

static void TestWeatherLayers() {
    ResetSpawns();
    g_StageId = 0;
    g_StageWeather = 21;
    SeedRandom(94);
    float y = 1560.0f - RandomRange(280);
    float x = RandomRange(1280) - 480.0f;
    SeedRandom(94);
    UpdateStageWeather(4);
    assert(g_SoundCount == 1 && g_LastSound == 105);
    assert(g_SpawnCount == 1 && g_LastSpawn.id == 41 && g_LastSpawn.layer == 1);
    assert(g_LastSpawn.x == x && g_LastSpawn.y == y);
    UpdateStageWeather(4);
    assert(g_SpawnCount == 1 && g_SoundCount == 1);
    UpdateStageWeather(4);
    assert(g_SpawnCount == 2 && g_LastSpawn.id == 42 && g_LastSpawn.layer == -1);

    ResetSpawns();
    g_StageId = 16;
    UpdateStageWeather(6);
    assert(g_SpawnCount == 2 && g_Spawns[0].id == 61 && g_Spawns[1].id == 62);
    assert(g_WeatherManager->tint.x == 0.05f);
    g_StageWeatherFrame = 14;
    UpdateStageWeather(6);
    assert(g_SpawnCount == 3 && g_LastSpawn.id == 63);
    UpdateStageWeather(21);
    assert(g_SpawnCount == 3 && g_WeatherManager->tint.x == 0);

    ResetSpawns();
    g_StageId = 17;
    UpdateStageWeather(8);
    assert(g_SpawnCount == 1 && g_LastSpawn.id == 81);
    assert(g_SoundCount == 1 && g_LastSound == 101);
    g_StageId = 0;
    UpdateStageWeather(21);
    ResetSpawns();
    UpdateStageWeather(8);
    assert(g_SpawnCount == 3 && g_Spawns[0].id == 81);
    assert(g_Spawns[1].id == 86 && g_Spawns[1].layer == -1 && g_Spawns[2].id == 82);
}

int main() {
    WeatherManager manager;
    assert(g_WeatherManager == &manager);
    assert(g_StageWeather == 21 && !g_StageWeatherFrame);
    CreateStageEffect(132, 18.25f, -370.5f, -1, 2);
    assert(g_SpawnCount == 1 && g_LastSpawn.id == 132);
    assert(g_LastSpawn.x == 18.25f && g_LastSpawn.y == -370.5f);
    assert(g_LastSpawn.direction == -1 && g_LastSpawn.layer == 2);
    TestMotion();
    TestInitialState();
    TestRayAndFade();
    TestDrops();
    TestScrollAndSky();
    TestWeatherSchedule();
    TestWeatherLayers();
    g_WeatherManager = 0;
    return 0;
}
