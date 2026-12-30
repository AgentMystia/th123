#define TH123_TEST_TABLE_LIFETIME
#include "../battle/test_support.h"
#include "../support/direct_input_stub.h"
#include "battle/pattern.h"
#include "core/resource_key.h"
#include "game/battle_loader.h"
#include "game/character_manager.h"
#include "game/common.h"
#include "game/scene_tasks.h"

#include <string>

// Keep the manager lifetimes, effect pool and track lookup intact. Only
// the asset requests and worker entry points are replaced for this test.
namespace {

std::string order;
int sounds;
int released;

} // namespace

CharacterManager* g_CharacterManager;

void CNumber::SetTexture(TextureHandle handle, int left, int top, int right, int bottom,
                         int columns, float spacing, int digits, int decimals, bool show_plus) {
    assert(this == &g_FrameRateNumber && handle == 222 && handle == g_FrameRateTexture);
    assert(!left && top == 148 && right == 10 && bottom == 162);
    assert(columns == 9 && !spacing && !digits && !decimals && !show_plus);
    assert(order.empty());
    order = "number";
}

ResourceHandle SoundManager::Load(const char* path) {
    assert(order == "number");
    char expected[64];
    wsprintfA(expected, "data/se/%03d.wav", sounds);
    assert(strcmp(path, expected) == 0);
    return ResourceHandle(++sounds);
}

void LoadCommonPatterns() {
    assert(sounds == 128);
    for (int i = 0; i < sounds; ++i)
        assert(g_SystemSounds[i] == i + 1);
    order += " patterns";
}

CharacterManager::CharacterManager() {
    assert(order == "number patterns");
    order += " characters";
}

void WeatherManager::Load() {
    assert(this == g_WeatherManager && g_BackgroundManager && g_PracticeSettings);
    CEffectManager<EffectObject>* effects =
        dynamic_cast<CEffectManager<EffectObject>*>(g_EffectManager);
    assert(effects && effects->textures.size() == 1 && effects->textures.front() == 222);
    assert(effects->pool.entries.size() == 256 && effects->active.empty());
    assert(g_TrackLabels.empty());
    order += " weather";
}

void DestroyBattleManagers() {
    assert(order == "number patterns characters weather");
    order += " battle";
}

void WeatherManager::Clear() {
    assert(this == g_WeatherManager && g_EffectManager);
    assert(capture.releases == released);
    order += " clear";
}

CharacterManager::~CharacterManager() {
    assert(capture.releases == released + 1);
    order += " retire";
}

void ReleaseCommonPatterns() {
    assert(order == "number patterns characters weather battle clear retire");
    order += " done";
}

int main() {
    assert(!g_FrameRateNumber.value && g_TrackLabels.empty());
    for (int i = 0; i < 128; ++i)
        assert(g_SystemSounds[i] == 0);
    released = capture.releases;
    LoadCommonResources();
    assert(g_TrackLabels.size() == 29);
    for (int id = 0; id <= 44; ++id) {
        char path[64];
        wsprintfA(path, "data/bgm/st%02d.ogg", id);
        unsigned int key = ResourceKey(path, strlen(path));
        std::map<unsigned int, short>::iterator it = g_TrackLabels.find(key);
        bool present = id <= 5 || (id >= 10 && id <= 22) ||
                       (id >= 30 && id <= 35) || (id >= 40 && id <= 43);
        assert((it != g_TrackLabels.end()) == present);
        if (present)
            assert(it->second == 900 + id);
    }
    DestroyCommonManagers();
    assert(order == "number patterns characters weather battle clear retire done");
    return 0;
}
