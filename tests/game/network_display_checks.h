#pragma once

#include "../graphics/test_device.h"
#include "graphics/renderer.h"
#include "input/font.h"

#include <assert.h>
#include <string.h>

CRenderer g_Renderer;
CTextureManager g_TextureManager;

static int bindings;
static int labels;
static int expected_height[2];

struct MatchSession : SessionFixture {
    void Prepare(const char* left, int h0, const char* right, int h1) {
        strcpy_s(identity.names[0], sizeof(identity.names[0]), left);
        strcpy_s(identity.names[1], sizeof(identity.names[1]), right);
        expected_height[0] = h0;
        expected_height[1] = h1;
        labels = 0;
        delay[0] = delay[1] = 0;
        server_scene.scene = client_scene.scene = input_packet.scene = 0;
        replay_id = 1;
        replay_offset = replay_length = catchup_frames = 23;
    }

    // Observe the handoff without opening any network connections.
    virtual void Reset() {
        assert(g_Network == this && !labels);
        assert(source_input == &g_KeyboardInput && selected_input == source_input);
        assert(local_player == &g_PlayerProfiles[0].controller);
        assert(players[0].manager == &inputs[0].manager);
        assert(players[1].manager == &inputs[1].manager);
        assert(delay[0] && delay[1] && !replay_id);
        assert(server_scene.scene == -1 && client_scene.scene == -1 && input_packet.scene == -1);
        assert(replay_offset == 23 && replay_length == 23 && catchup_frames == 23);
        ++bindings;
    }

    void CheckNames() const {
        assert(labels == 2);
        for (int i = 0; i < 2; ++i) {
            const CSprite& sprite = name_sprites[i];
            assert(name_textures[i] == i + 1 && sprite.texture == name_textures[i]);
            assert(sprite.width == 128 && sprite.height == (i ? 32 : 16));
            assert(sprite.vertices[3].u == 1 && sprite.vertices[3].v == (i ? 1.0f : 0.5f));
        }
    }
};

TextureHandle CTextureManager::CreateText(const char* text, CFont* font, unsigned width,
                                          unsigned height, int* text_width, int* text_height) {
    assert(g_Network->replay_offset == -1 && !g_Network->replay_length && !g_Network->catchup_frames);
    assert(width == 128 && height == 32 && !text_width && !text_height);
    assert(labels < 2 && !strcmp(text, g_Network->identity.names[labels]));
    const FontStyle& style = font->style;
    const char face[] = "\x82\x6c\x82\x72\x20\x83\x53\x83\x56\x83\x62\x83\x4e";
    assert(!strcmp(style.face, face) && style.weight == FW_LIGHT);
    assert(style.outline && !style.italic && !style.wrap);
    assert(style.height == expected_height[labels] && !style.margin_x);
    assert(style.margin_y == (14 - style.height) / 2 && !style.spacing && style.line_spacing == 2);
    assert(font->gradient[0] == 0xffffff);
    assert(font->gradient[style.height - 1] == (labels ? 0xff8080 : 0xa0a0ff));
    return ++labels;
}

void CTextureManager::GetSize(TextureHandle texture, unsigned* width, unsigned* height) {
    assert(texture == labels);
    *width = 128;
    *height = 32;
}

bool CTextureManager::Release(TextureHandle) {
    assert(false);
    return false;
}

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle) {
    assert(false);
    return 0;
}

void CTextureManager::Bind(TextureHandle, unsigned) {
    assert(false);
}
