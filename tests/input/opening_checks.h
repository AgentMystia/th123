#pragma once

#include <mmsystem.h>

static void TestOpeningDraw(Opening& scene, OpeningLayer& layer) {
    AttachDevice();
    g_Log.draw_count = 0;
    int ends = g_Log.ends;
    g_Log.begin_result = E_FAIL;
    assert(!scene.Draw() && !g_Log.draw_count && g_Log.ends == ends);
    g_Log.begin_result = D3D_OK;
    assert(scene.Draw() && g_Log.ends == ends + 1 && g_Log.draw_count == 1);
    assert(FindDraw(layer.textures[0]).vertices[0].color == 0xc8123456);
    assert(g_Log.sampler[D3DSAMP_ADDRESSU] == D3DTADDRESS_WRAP);
    assert(g_Log.sampler[D3DSAMP_ADDRESSV] == D3DTADDRESS_WRAP);
    assert(g_Renderer.state.filter == kFilterPoint && g_Renderer.state.blend == kBlendAlpha);
    layer.frame = 3;
    g_Log.draw_count = 0;
    assert(scene.Draw() && g_Log.draw_count == 1 && DrawsForTexture(layer.textures[1]) == 1);
}

static void TestOpening() {
    g_MenuController->Clear();
    int starts = track_starts;
    int cues = track_cues;
    // Two frames in a single layer, an invisible rectangle, and an invalid target.
    opening_source = "bgm:fixture\nbpm:0,120\npic:1,first,3,1,1\npic:1,second,3,0,1\n"
                     "rect:2,64,40,0,0,1\ninterval:1,50\nx:3,0,0,9,1\n"
                     "alpha:1,0,0,200,0\nr:1,0,0,18,0\ng:1,0,0,52,0\nb:1,0,0,86,0\n"
                     "x:1,0,0,12,0\ny:1,0,2,20,1\nnotify:0\nplay:0\n"
                     "bpm:2,60\nu:1,2.5,0,1,0\nalpha:1,2,1,0,2\nend:10000";
    Opening scene;
    OpeningScript& script = scene.opening;
    assert(script.layers.size() == 2 && script.layers_by_id.size() == 2);
    assert(script.cues.size() == 10 && script.duration == 9999000);
    OpeningLayer& layer = *script.layers_by_id[1];
    assert(&layer == &script.layers.front() && layer.textures.size() == 2);
    assert(layer.interval == 50 && layer.sprites.size() == 2);
    assert(layer.address_u == D3DTADDRESS_CLAMP && layer.address_v == D3DTADDRESS_CLAMP);
    assert(script.layers_by_id[2]->textures.empty() && !script.layers_by_id[2]->alpha);
    assert(scene.Update() == kSceneOpening && track_cues == cues + 1 && track_starts == starts + 1);
    assert(script.notification == 1 && script.elapsed == 0 && script.cues.size() == 3);
    assert(layer.x == 12 && layer.y == 0 && layer.alpha == 200 && !layer.frame);
    TestOpeningDraw(scene, layer);

    // Let every motion complete without waiting for wall time.
    script.started = timeGetTime() - 4000;
    script.elapsed = 4000;
    assert(scene.Update() == kSceneOpening && !script.notification && script.cues.empty());
    assert(layer.y == 20 && layer.u == 1 && !layer.alpha && layer.frame == script.elapsed / 50);
    g_MenuController->held.buttons[0] = 1;
    assert(scene.Update() == kSceneTitle && track_starts == starts + 1);
    g_MenuController->Clear();
    script.duration = 0;
    assert(scene.Update() == kSceneTitle);
    opening_source = NULL;
    assert(!script.Load("data/scene/opening/opening.txt") && script.layers.size() == 2);
    TextureHandle first = layer.textures[0];
    script.Clear();
    assert(!textures[first].live && script.layers.empty() && script.layers_by_id.empty());
    assert(script.script.factories.empty() && script.script.commands.empty());
}
