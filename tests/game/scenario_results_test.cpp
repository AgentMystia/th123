#define CINTERFACE
#include "game/scenario_results.h"
#include "core/random.h"
#include "input/progress.h"
#include "../graphics/device_log.h"
#include "result_design.h"

namespace {

GameProgress progress;
int reward_requests;
int releases;
int gears;
int tiles;

void CheckAnimation(ScenarioResults& screen) {
    assert(!screen.visible && !screen.Update());
    screen.Draw();
    assert(!panels && !tiles && !gears);
    assert(screen.title->visible && screen.rows[2]->visible);
    assert(screen.rank_tile.uv_step.x == 0.125f && screen.rank_tile.uv_step.y == 1);
    assert(screen.rank_tile.transform.origin.x == 32 && screen.rank_tile.transform.origin.y == 32);

    screen.Adjust(-5, -2, 1);
    assert(screen.ranks[0] == 0 && screen.ranks[1] == 1 && screen.ranks[2] == 4);
    screen.Adjust(0, 0, -1);
    screen.Hide();
    assert(screen.ranks[0] == 0 && screen.ranks[2] == 3);
    screen.Show();
    screen.Dismiss();
    assert(screen.visible && screen.phase == ScenarioResults::kFadeIn && !reward_requests);
    for (int i = 0; i <= 30; ++i) {
        assert(screen.phase == ScenarioResults::kFadeIn && screen.frame == i);
        assert(screen.Update());
        assert(screen.opacity == i * 255 / 30);
    }
    for (int i = 0; i <= 75; ++i) {
        assert(screen.phase == ScenarioResults::kReveal && screen.frame == i);
        assert(screen.Update());
        if (i == 14) {
            assert(screen.rows[0]->offset.x == 640 && !screen.colors[0]);
        } else if (i == 15) {
            assert(screen.colors[0] == 0xffffff && !screen.colors[1]);
        } else if (i == 30) {
            assert(screen.colors[0] == 0xffffffff && screen.scales[0] == 1);
            assert(screen.scales[1] == 3 && !screen.colors[2]);
        } else if (i == 45) {
            assert(screen.rows[0]->offset.x == 0 && screen.scales[2] == 3);
        }
    }
    assert(screen.phase == ScenarioResults::kWait && screen.frame == 0);
    assert(screen.Update() && !screen.frame);
    for (int i = 0; i < ScenarioResults::kRows; ++i) {
        assert(screen.rows[i]->offset.x == 0 && screen.rows[i]->offset.y == 0);
        assert(screen.colors[i] == 0xffffffff && screen.scales[i] == 1);
    }
    screen.Draw();
    assert(gears == 1 && panels == 1 && tiles == 3);
    assert(g_Log.draw_count == 1 && g_Log.draws[0].vertices[0].color == 0xbf000000);
}

void CheckDismissal(ScenarioResults& screen) {
    // Seed 5489 yields 2, 0, 2 for three draws with limit 3. The rank-zero
    // row consumes its draw and fails, the two remaining rows earn a reward.
    SeedRandom(5489);
    screen.Dismiss();
    assert(screen.phase == ScenarioResults::kFadeOut && !screen.frame && reward_requests == 2);
    screen.Dismiss();
    assert(reward_requests == 2 && RandomU32() == 3586334585U);
    for (int i = 0; i <= 60; ++i) {
        assert(screen.frame == i && screen.Update());
        assert(screen.opacity == (60 - i) * 255 / 60);
        if (i == 20)
            assert(screen.rows[0]->offset.x < 0 && screen.rows[1]->offset.x == 0);
    }
    assert(!screen.visible && !screen.frame && !screen.Update());
    screen.Dismiss();
    assert(reward_requests == 2);
    for (int i = 0; i < ScenarioResults::kRows; ++i) {
        assert(screen.ranks[i] == 3 && !screen.colors[i] && screen.rows[i]->offset.x == 640);
    }
}

} // namespace

GameProgress* GetGameProgress() { return &progress; }
bool GameProgress::QueueRandomReward() { ++reward_requests; return true; }

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle) {
    assert(false);
    return 0;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    assert(!strcmp(path, "data/infoeffect/result/rankFont.bmp") && !width && !height);
    return TextureHandle(33);
}
void CTextureManager::GetSize(TextureHandle texture, unsigned int* width, unsigned int* height) {
    assert(texture == 33);
    *width = 512;
    *height = 64;
}
bool CTextureManager::Release(TextureHandle texture) {
    assert(texture == 33 && !releases);
    ++releases;
    return true;
}

void DrawMenuGears(unsigned char alpha) { assert(alpha == 255); ++gears; }
void CTile::Draw(float x, float y, int column, int row) {
    const int expected[] = {0, 1, 3};
    assert(tiles < 3 && column == expected[tiles] && row == 0);
    assert(x == (tiles + 1) * 20 && y == (tiles + 1) * 10);
    assert(transform.scale.x == 1 && transform.scale.y == 1);
    assert(vertices[0].color == 0xffffffff);
    ++tiles;
}

int main() {
    AttachDevice();
    {
        ScenarioResults results;
        CheckAnimation(results);
        CheckDismissal(results);
    }
    assert(releases == 1 && clears == 1);
    return 0;
}
