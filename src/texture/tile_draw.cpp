#include "graphics/tile.h"
#include "graphics/quad.h"
#include "graphics/renderer.h"
#include "graphics/texture_binding.h"

void CTile::Draw(float x, float y, int column, int row) {
    PlaceQuad(*this, x, y);
    vertices[0].u = column * uv_step.x + uv_origin.x;
    vertices[0].v = row * uv_step.y + uv_origin.y;
    vertices[1].u = (column + 1) * uv_step.x + uv_origin.x;
    vertices[1].v = vertices[0].v;
    vertices[2].u = vertices[0].u;
    vertices[2].v = (row + 1) * uv_step.y + uv_origin.y;
    vertices[3].u = vertices[1].u;
    vertices[3].v = vertices[2].v;
    RotateQuad(*this, x, y);
    BindTexture(g_TextureManager, texture, 0);
    g_Renderer.Submit(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(SpriteVertex),
                      D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}
