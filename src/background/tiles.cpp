#include "background/background.h"

#include <windows.h>

void BackgroundBase::LoadTiles(int stage, int y_offset, int layout) {
    enum { kTileSize = 256, kCenterX = 700, kCenterY = 860 };

    tile_textures.assign(kTileCount, TextureHandle());
    tiles.assign(kTileCount, CEffectSprite());
    char path[MAX_PATH];
    if (layout >= 1) {
        for (int i = 0; i < kTileCount; ++i) {
            int x = (i % kTileColumns) * kTileSize;
            int y = (i / kTileColumns) * kTileSize;
            wsprintfA(path, "data/background/BG%02d/0000[%02d][%02d].bmp", stage,
                      i / kTileColumns + 1, i % kTileColumns + 1);
            unsigned int width, height;
            tile_textures[i] = g_TextureManager.Load(path, &width, &height);
            if (tile_textures[i]) {
                // A large first image contains the entire background.
                if (i == 0 && (width > kTileSize || height > kTileSize)) {
                    tiles[0].SetTexture(tile_textures[0], 0, 0, width, height,
                                        kCenterX - x, kCenterY + y_offset - y);
                    break;
                }
                tiles[i].SetTexture(tile_textures[i], 0, 0, kTileSize, kTileSize,
                                    kCenterX - x, kCenterY + y_offset - y);
            }
        }
    } else {
        for (int i = 0; i < kTileCount; ++i) {
            int x = (i % kTileColumns) * kTileSize;
            int y = (i / kTileColumns) * kTileSize;
            wsprintfA(path, "data/background/BG%02d/0000_%02d.bmp", stage, i);
            tile_textures[i] = g_TextureManager.Load(path, 0, 0);
            if (tile_textures[i]) {
                tiles[i].SetTexture(tile_textures[i], 0, 0, kTileSize, kTileSize,
                                    kCenterX - x, kCenterY + y_offset - y);
            }
        }
    }
}
