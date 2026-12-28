#include "background/manager.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

void BackgroundManager::DrawOverlay() {
    if (visibility == 255) {
        return;
    }

    unsigned int width, height;
    if (!textures[0]) {
        textures[0] = textures[1];
    }
    g_TextureManager.GetSize(textures[0], &width, &height);
    vertices[0].u0 = u[0];
    vertices[0].v0 = v[0];
    vertices[1].u0 = u[0] + 640.0 / float(width);
    vertices[1].v0 = vertices[0].v0;
    vertices[2].u0 = vertices[0].u0;
    vertices[2].v0 = v[0] + 480.0 / float(height);
    vertices[3].u0 = vertices[1].u0;
    vertices[3].v0 = vertices[2].v0;

    // The second texture runs in the opposite horizontal direction.
    if (!textures[1]) {
        textures[1] = textures[0];
    }
    g_TextureManager.GetSize(textures[1], &width, &height);
    vertices[0].u1 = u[1] + 640.0 / float(width);
    vertices[0].v1 = v[1];
    vertices[1].u1 = u[1];
    vertices[1].v1 = vertices[0].v1;
    vertices[2].u1 = vertices[0].u1;
    vertices[2].v1 = v[1] + 480.0 / float(height);
    vertices[3].u1 = vertices[1].u1;
    vertices[3].v1 = vertices[2].v1;

    g_TextureManager.Bind(textures[0], 0);
    g_TextureManager.Bind(textures[1], 1);
    ID3DXEffect* effect = overlay.effect;
    D3DXVECTOR4 first(0.5f, 0.5f, 1, 1);
    D3DXVECTOR4 second(0.5f, 0.5f, 1, 1);
    unsigned int alpha = ((255 - visibility) * 3) >> 2;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color =
        (alpha << 24) | 0xffffff;
    effect->SetVector("v4Arg0", &first);
    effect->SetVector("v4Arg1", &second);
    effect->CommitChanges();
    effect->Begin(0, 0);
    effect->BeginPass(0);
    g_Renderer.Draw(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(OverlayVertex),
                    D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2);
    effect->EndPass();
    effect->End();
}
