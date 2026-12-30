#include "background/manager.h"
#include "battle/info_manager.h"
#include "battle/screen_fade.h"
#include "battle/weather.h"
#include "input/font.h"
#include "io/package_file.h"
#include "sound/direct_sound.h"
#include "sound/track_state.h"

#include <assert.h>

// No device is bound during static initialization or teardown.
void CRenderer::OnDeviceLost() { assert(false); }
void CRenderer::OnDeviceReset() { assert(false); }

int main() {
    assert(!g_Renderer.device && !g_Renderer.present_pending);
    assert(g_Renderer.state.depth_func == D3DCMP_LESSEQUAL);
    assert(!g_Renderer.state.depth_test && !g_Renderer.state.depth_write);
    assert(!g_Renderer.state.alpha_blend && !g_StencilValue);
    assert(g_MipLevels == 1 && !g_BaseMip && !g_PackageCount);
    assert(!g_SoundDevice && !g_Primary && !g_Listener);
    assert(!g_CurrentTrack && g_TrackPath.empty());

    assert(!g_CardWidth && !g_CardHeight && !g_CardBannerTexture);
    assert(g_SystemCardTextures.empty() && g_SystemCards.empty());
    assert(!g_CardFont.dc && g_CardFont.gradients.empty());
    assert(g_CardFont.style.weight == FW_NORMAL && g_CardFont.style.unknown_114 == 100000);
    assert(!g_WeatherId && !g_ForecastId && !g_VisibleWeather && !g_WeatherTimer);
    assert(!g_StageId && !g_Difficulty && !g_BattleFrame);
    assert(!g_Camera.scale && !g_Camera.fighter_x[0] && !g_Camera.fighter_y[1]);
    assert(!g_ScreenFade.alpha && !g_ScreenFade.speed && !g_ScreenFade.color);
    for (int i = 0; i < kStageWidth; ++i)
        assert(g_GroundHeight[i] == 0);

    // Leave allocations behind for the registered static destructors.
    g_TrackPath = "fixture/long-track-name";
    g_SystemCards[3].name = "fixture/long-card-name";
    g_SystemCardTextures.push_back(21);
    return 0;
}
