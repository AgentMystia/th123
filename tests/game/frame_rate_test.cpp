// Exercise the real numeric renderer against a device that records submitted vertices.
#define CINTERFACE
#include "../graphics/device_log.h"
#include "../support/session_fixture.h"
#include "framework/application.h"
#include "game/common.h"
#include "game/state.h"
#include "io/game_config.h"

ApplicationSettings::ApplicationSettings() {}
Application::Application() {}
Application g_Application;
CNumber g_FrameRateNumber;

static void CheckGlyph(int index, int glyph, float x) {
    assert(index < g_Log.draw_count);
    const SpriteVertex& vertex = g_Log.draws[index].vertices[0];
    assert(vertex.x == x - 0.5f && vertex.y == 465.5f);
    assert(vertex.u == (glyph % 9) * (10.0f / 256));
    assert(vertex.v == (148 + (glyph / 9) * 14) / 256.0f);
}

int main() {
    AttachDevice();
    // Match the common frame-rate sheet's rectangle. Handle zero is a 256x256 sheet.
    CNumber& number = g_FrameRateNumber;
    number.tile.SetTexture(0, 0, 148, 10, 14);
    number.width = 10;
    number.spacing = 0;
    number.columns = 9;
    number.scale.x = number.scale.y = 1;

    SessionFixture session;
    session.frame_value = -12;
    g_Network = &session;
    g_Config.show_fps = false;
    DrawFrameRate();
    assert(!g_Log.draw_count && !session.frame_queries);

    g_Network = 0;
    g_Application.update_fps = 63;
    g_Application.draw_fps = 58;
    g_Config.show_fps = true;
    DrawFrameRate();
    assert(g_Log.draw_count == 2);
    CheckGlyph(0, 3, 630);
    CheckGlyph(1, 6, 620);

    g_Log.draw_count = 0;
    g_Application.update_fps = 0;
    g_Network = &session;
    DrawFrameRate();
    assert(g_Log.draw_count == 4 && session.frame_queries == 1);
    CheckGlyph(0, 0, 630);
    CheckGlyph(1, 2, 0);
    CheckGlyph(2, 1, -10);
    CheckGlyph(3, 11, -20);
    g_Network = 0;
    return 0;
}
