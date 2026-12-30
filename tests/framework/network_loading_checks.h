#pragma once

static unsigned textures;
static TextureHandle released[7];
static int release_count;

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle handle) {
    static IDirect3DTexture9* texture = &g_TestTexture;
    assert(handle.value && handle.value <= textures);
    return &texture;
}

TextureHandle CTextureManager::Load(const char* path, unsigned* width, unsigned* height) {
    const char* files[] = {
        "data/scene/logo/kitou.bmp",
        "data/scene/logo/gear.bmp",
        "data/guide/22.bmp"
    };
    assert(textures < 7);
    unsigned index = textures == 6 ? 2 : textures % 2;
    assert(!strcmp(path, files[index]));
    TextureHandle handle(++textures);
    if (width || height) {
        assert(index && width && height);
        GetSize(handle, width, height);
    }
    return handle;
}

void CTextureManager::GetSize(TextureHandle texture, unsigned* width, unsigned* height) {
    if (texture == 7) {
        *width = 256;
        *height = 16;
    } else if (texture.value % 2 == 0) {
        *width = 64;
        *height = 32;
    } else {
        *width = 640;
        *height = 480;
    }
}

bool CTextureManager::Release(TextureHandle texture) {
    assert(release_count < 7);
    released[release_count++] = texture;
    return true;
}

template<class Scene>
static void TestLoading(int id, int battle) {
    int before = release_count;
    {
        Scene scene;
        assert(pending == kLoadBattle && scene.Update() == id && scene.frame == 1);
        pending = 0;
        assert(scene.Update() == battle && scene.frame == 2);
    }
    assert(release_count == before + 2);
    assert(released[before] == before + 1 && released[before + 1] == before + 2);
}

static void TestWatchLoading() {
    Session session;
    g_Network = &session;
    g_GameMode = kSpectatorMode;
    {
        CLoadingWatch scene;
        assert(session.scene == kSceneSelect && scene.guide.visible && !scene.guide.alpha);
        assert(!scene.frame && scene.state == CLoadingWatch::kWaiting && !pending);
        assert(scene.gear.transform.origin.x == 31.5f && scene.gear.transform.origin.y == 15.5f);
        scene.Enter(kSceneTitle);
        assert(!tracks);
        scene.Enter(kSceneBattleWatch);
        assert(tracks == 1);
        assert(scene.Update() == kSceneLoadingWatch && watch_polls == 1 && session.reads == 1);
        assert(scene.frame == 1 && scene.guide.alpha == 15);
        assert(scene.Draw() && g_Log.draw_count == 4 && g_Log.ends == 1);
        assert(g_Log.draws[0].texture == 5 && g_Log.draws[1].texture == 6);
        assert(g_Log.draws[2].texture == 6 && g_Log.draws[3].texture == 7);
        assert(scene.gear.transform.rotation == -1 && g_Renderer.state.filter == kFilterPoint);
        g_Log.begin_result = D3DERR_DEVICELOST;
        assert(!scene.Draw() && g_Log.ends == 1);
        g_Log.begin_result = D3D_OK;

        session.disconnected = true;
        assert(scene.Update() == kSceneTitle);
        session.disconnected = false;
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(scene.Update() == kSceneTitle);
        SetKeyHeld(DIK_ESCAPE, 0);
        MenuInput()->held.buttons[0] = 1;
        assert(scene.Update() == kSceneTitle && session.reads == 1);
        MenuInput()->Clear();

        session.setup_ready = true;
        assert(scene.Update() == kSceneLoadingWatch && pending == kLoadBattle);
        assert(scene.state == CLoadingWatch::kLoading && session.reads == 2);
        assert(g_Replay.header.players == 3 && g_Replay.rounds.size() == 1);
        assert(g_Replay.current->seed == 42 && g_Replay.header.mode == kSpectatorMode);
        assert(GetMatchSetup()->players[0].controller == &g_Replay.playback_controllers[0]);
        session.disconnected = true;
        assert(scene.Update() == kSceneLoadingWatch && session.reads == 2);
        pending = kLoadCommon;
        assert(scene.Update() == kSceneBattleWatch && watch_polls == 7);
        pending = 0;
    }
    assert(release_count == 7 && released[4] == 6 && released[5] == 5 && released[6] == 7);
    g_Network = NULL;
}
