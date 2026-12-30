// Exercise the design stream, texture pool, typed objects and the draw cursor
// with a local layout and two memory-backed atlas textures.
#include "image_fixture.h"
#include "bitmap_files.h"
#include "graphics/design_elements.h"

#include <stdexcept>
#include <vector>

namespace {

const char kLayout[] = "ui\\layout.dat";
const unsigned kWidth = 128;
const unsigned kHeight = 64;
unsigned pixels[kWidth * kHeight];
IDirect3DTexture9 meter_sheet;
IDirect3DTexture9* const sheets[] = {&g_TestTexture, &meter_sheet};
IDirect3DSurface9 surface;
int uploads;
int creates;
int releases;
int size_queries;

void WriteSheet(const char* path, unsigned int color) {
    pixels[0] = color;
    BitmapView source = {kWidth, kHeight, kWidth, 32, 0,
                         reinterpret_cast<unsigned char*>(pixels)};
    WriteBitmap(path, source);
    pixels[0] = 0;
}

HRESULT WINAPI Lock(IDirect3DTexture9*, UINT level, D3DLOCKED_RECT* rect, const RECT*, DWORD) {
    assert(!level);
    rect->pBits = pixels;
    rect->Pitch = kWidth * 4;
    return D3D_OK;
}

HRESULT WINAPI Unlock(IDirect3DTexture9* texture, UINT level) {
    assert(!level && uploads < 2 && texture == sheets[uploads]);
    assert(pixels[0] == (uploads ? 0xff556677 : 0xff112233));
    ++uploads;
    return D3D_OK;
}

HRESULT WINAPI GetSurface(IDirect3DTexture9* texture, UINT level, IDirect3DSurface9** result) {
    assert(!level && (texture == sheets[0] || texture == sheets[1]));
    ++size_queries;
    *result = &surface;
    return D3D_OK;
}

HRESULT WINAPI Describe(IDirect3DSurface9* image, D3DSURFACE_DESC* desc) {
    assert(image == &surface);
    desc->Width = kWidth;
    desc->Height = kHeight;
    return D3D_OK;
}

ULONG WINAPI DropSurface(IDirect3DSurface9* image) {
    assert(image == &surface);
    return 0;
}

ULONG WINAPI DropSheet(IDirect3DTexture9* texture) {
    assert(releases < 2 && texture == sheets[releases]);
    ++releases;
    return 0;
}

void Integer(CFileWriter& out, int value) {
    assert(out.Write(&value, sizeof(value)));
}

void Region(CFileWriter& out, const char* name, int x, int y, int width, int height) {
    Integer(out, int(strlen(name)));
    assert(out.Write(name, DWORD(strlen(name))));
    Integer(out, x);
    Integer(out, y);
    Integer(out, width);
    Integer(out, height);
}

void Element(CFileWriter& out, int id, char kind) {
    Integer(out, id);
    assert(out.Write(&kind, 1));
}

void WriteLayout() {
    CFileWriter out(kLayout);
    assert(out.IsOpen());
    Integer(out, 1);
    Integer(out, 3);
    Region(out, "art.bmp", 8, 4, 64, 32);
    Region(out, "meter.bmp", 3, 7, 32, 16);
    Region(out, "missing.bmp", 0, 0, 8, 8);

    Integer(out, 9);
    Element(out, 0, 0);
    Integer(out, 0);
    Integer(out, 120);
    Integer(out, 30);
    Integer(out, 3);
    Element(out, 31, 1);
    Integer(out, -20);
    Integer(out, 40);
    Element(out, 50, -1); // Unknown tag. The following element still gets read.
    for (int i = 0; i < 4; ++i) {
        Element(out, 40 + i, char(2 + i));
        Integer(out, 1);
        Integer(out, i);
        Integer(out, -i);
        Integer(out, i);
    }
    Element(out, 90, 6);
    Integer(out, 0);
    Integer(out, 11);
    Integer(out, -12);
    Integer(out, 9);
    Integer(out, 14);
    Integer(out, 10);
    Integer(out, -3);
    Integer(out, 6);
    Integer(out, 2);
    Element(out, 31, 1);
    Integer(out, 70);
    Integer(out, 80);
}

void CheckTextureSlots() {
    // The source handle may be part of the vector being grown or cleared.
    std::vector<TextureHandle> slots;
    slots.assign(3, TextureHandle(17));
    slots[2] = TextureHandle(29);
    slots.insert(slots.begin() + 1, 2, slots.back());
    assert(slots.size() == 5 && slots[0] == 17 && slots[1] == 29);
    assert(slots[2] == 29 && slots[3] == 17 && slots[4] == 29);

    // In-place insertion exercises both sizes of the suffix being moved.
    slots.assign(2, slots.back());
    slots.insert(slots.begin() + 1, 2, TextureHandle(41));
    slots.insert(slots.begin() + 2, 1, slots.front());
    assert(slots.size() == 5 && slots[0] == 29 && slots[1] == 41);
    assert(slots[2] == 29 && slots[3] == 41 && slots[4] == 29);

    try {
        slots.at(slots.size());
        assert(false);
    } catch (const std::out_of_range&) {
    }
    try {
        // The existing slots put this count over the limit before allocation.
        slots.insert(slots.begin(), slots.max_size(), slots.front());
        assert(false);
    } catch (const std::length_error&) {
    }
    assert(slots.size() == 5 && slots[1] == 41 && slots[4] == 29);
}

void CheckEmpty() {
    {
        CFileWriter out(kLayout);
        assert(out.IsOpen());
        Integer(out, 1);
        Integer(out, 0);
        Integer(out, 0);
    }
    CDesignBase empty;
    empty.Load(kLayout);
    assert(empty.objects.empty() && empty.by_id.empty() && empty.textures.empty());
    assert(empty.cursor == empty.objects.end());
    assert(DeleteFileA(kLayout));

    // Each atlas region takes 16 bytes. This count cannot fit in a 32-bit
    // vector, so reject it before reading a filename or uploading a texture.
    {
        CFileWriter out(kLayout);
        assert(out.IsOpen());
        Integer(out, 1);
        Integer(out, 0x10000000);
    }
    try {
        empty.Load(kLayout);
        assert(false);
    } catch (const std::length_error&) {
    }
    assert(empty.objects.empty() && empty.by_id.empty() && empty.textures.empty());
    assert(!creates && !uploads);
    assert(DeleteFileA(kLayout));
#ifndef TH123_MATCH_RETAIL_LAYOUT
    empty.Load(kLayout);
    assert(empty.objects.empty() && empty.textures.empty());
    {
        CFileWriter out(kLayout);
        assert(out.IsOpen());
        Integer(out, 1);
        Integer(out, 1);
        Integer(out, MAX_PATH);
    }
    empty.Load(kLayout);
    assert(empty.objects.empty() && empty.textures.size() == 1 && !empty.textures[0]);
    empty.Clear();
    assert(DeleteFileA(kLayout));
#endif
}

void CheckIndex() {
    const int ids[] = { 60, 20, 40, 80, 100, 90, 15, 12, 13, 1, 20, 0 };
    const int sorted[] = { 1, 12, 13, 15, 20, 40, 60, 80, 90, 100 };
    {
        CFileWriter out(kLayout);
        assert(out.IsOpen());
        Integer(out, 1);
        Integer(out, 0);
        Integer(out, _countof(ids));
        for (unsigned i = 0; i < _countof(ids); ++i) {
            Element(out, ids[i], 1);
            Integer(out, i);
            Integer(out, ids[i]);
        }
    }
    CDesignBase layout;
    layout.Load(kLayout);
    assert(layout.objects.size() == _countof(ids));
    assert(layout.by_id.size() == _countof(sorted));
    CDesignBase::Index::const_iterator it = layout.by_id.begin();
    for (unsigned i = 0; i < _countof(sorted); ++i, ++it) {
        assert(it != layout.by_id.end() && it->first == sorted[i]);
        assert(it->second->position.y == sorted[i] && !it->second->visible);
    }
    assert(it == layout.by_id.end());
    CDesignObjectBase* item;
    layout.Find(item, 20);
    assert(item && item->position.x == 1); // Keep the first object for a duplicate ID.
    assert(layout.objects.back()->visible && !layout.by_id.count(0));
    layout.Clear();
    assert(DeleteFileA(kLayout));
}

void CheckObjects(CDesignBase& layout) {
    assert(layout.objects.size() == 8 && layout.by_id.size() == 6);
    assert(layout.cursor == layout.objects.begin());
    assert(layout.textures.size() == 3 && layout.textures[0] && layout.textures[1]);
    assert(layout.textures[0] != layout.textures[1] && !layout.textures[2]);
    CDesignSprite* art = static_cast<CDesignSprite*>(layout.objects.front());
    assert(art->visible && art->position.x == 120 && art->position.y == 30);
    assert(art->sprite.texture == layout.textures[0]);
    assert(art->sprite.width == 64 && art->sprite.height == 32);
    assert(art->sprite.transform.origin.x == -8 && art->sprite.transform.origin.y == -4);
    assert(art->sprite.transform.scale.x == -1 && art->sprite.transform.scale.y == 1);

    CDesignObjectBase* location;
    layout.Find(location, 31);
    assert(location && !location->visible);
    assert(location->position.x == -20 && location->position.y == 40);
    assert(layout.objects.back()->position.x == 70 && !layout.objects.back()->visible);
    assert(!layout.by_id.count(50) && !layout.by_id.count(0));

    for (int i = 0; i < 4; ++i) {
        CDesignGage* meter;
        layout.Find(meter, 40 + i);
        assert(meter && !meter->visible && meter->position.x == i && meter->position.y == -i);
        CGage& bar = meter->gage;
        assert(bar.texture == layout.textures[1] && int(bar.direction) == i);
        assert(bar.transform.origin.x == 0 && bar.transform.origin.y == 0);
        assert(bar.transform.scale.x == ((i & 1) ? -1 : 1));
        assert(bar.width == 32 && bar.height == 16);
        assert(bar.uv_width == 0.25f && bar.uv_height == 0.25f);
        assert(bar.vertices[0].u == 0 && bar.vertices[0].v == 0);
        assert(bar.vertices[3].u == 0.25f && bar.vertices[3].v == 0.25f);
        assert(bar.vertices[3].color == 0xffffffff && bar.vertices[2].z == 0.5f);
    }
    CDesignNumber* score;
    layout.Find(score, 90);
    assert(score && !score->visible && score->position.x == 11 && score->position.y == -12);
    CNumber& number = score->number;
    assert(number.tile.texture == layout.textures[0]);
    assert(number.tile.width == 9 && number.tile.height == 14);
    assert(number.width == 9 && number.spacing == -3 && number.columns == 10);
    assert(number.digits == 6 && number.decimals == 2 && !number.show_plus);
    assert(number.scale.x == 1 && number.scale.y == 1 && !number.value);
    assert(size_queries == 6);

    layout.Draw();
    assert(layout.cursor == layout.objects.begin() && g_Log.draw_count == 1);
    assert(g_Log.draws[0].texture == layout.textures[0]);
    number.SetTexture(layout.textures[1], 8, 4, 20, 19, 12, 1.5f, 3, 0, true);
    assert(number.width == 12 && number.tile.height == 15 && number.spacing == 1.5f);
    assert(number.columns == 12 && number.show_plus && number.digits == 3 && !number.decimals);
}

} // namespace

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9* device, UINT width, UINT height,
                                            UINT levels, DWORD usage, D3DFORMAT format,
                                            D3DPOOL pool, IDirect3DTexture9** result) {
    assert(device == g_GraphicsDevice.device && levels == 1 && !usage);
    assert(width == kWidth && height == kHeight && format == D3DFMT_A8R8G8B8);
    assert(pool == D3DPOOL_MANAGED && result && !*result && creates < 2);
    *result = sheets[creates++];
    return D3D_OK;
}

int main() {
    CheckTextureSlots();
    AttachDevice();
    IDirect3DSurface9Vtbl surface_api = {};
    surface_api.GetDesc = Describe;
    surface_api.Release = DropSurface;
    surface.lpVtbl = &surface_api;
    IDirect3DTexture9Vtbl texture_api = {};
    texture_api.GetSurfaceLevel = GetSurface;
    texture_api.LockRect = Lock;
    texture_api.UnlockRect = Unlock;
    texture_api.Release = DropSheet;
    sheets[0]->lpVtbl = sheets[1]->lpVtbl = &texture_api;
    g_MipLevels = 1;
    assert(CreateDirectoryA("ui", 0));
    CheckEmpty();
    CheckIndex();
    WriteSheet("ui\\art.bmp", 0xff112233);
    WriteSheet("ui\\meter.bmp", 0xff556677);
    WriteLayout();

    CDesignBase layout;
    layout.Load(kLayout);
    assert(uploads == 2 && creates == 2);
    CheckObjects(layout);
    layout.Clear();
    assert(layout.objects.empty() && layout.textures.empty() && releases == 2);
    assert(DeleteFileA("ui\\art.bmp") && DeleteFileA("ui\\meter.bmp"));
    assert(DeleteFileA(kLayout) && RemoveDirectoryA("ui"));
    return 0;
}
