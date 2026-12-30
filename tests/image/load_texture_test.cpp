// Feed the real texture manager synthetic DDS, BMP and CV2 files.
#include "image_fixture.h"
#include "bitmap_files.h"
#include "io/resource_reader.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <ddraw.h>
#pragma warning(pop)

namespace {

const unsigned kPitch = 24;
const unsigned kBytes = kPitch * 4;
unsigned char pixels[3][kBytes];
IDirect3DTexture9 texture;
unsigned short* colors;

struct Upload {
    unsigned width, height, levels;
    D3DFORMAT format;
    int creates, locks, unlocks, releases;
    int failed_level;
    HRESULT create_result;
    bool dds;
} upload;

struct BitmapRequest {
    const char* path;
    const BitmapView* bitmap;
};

const BitmapRequest* requests;
int request_count;
int reads;

bool probe_dds;

HANDLE OpenFixture(const char* path) {
    // The manager probes for a DDS container before trying the base mip.
    if (probe_dds) {
        probe_dds = false;
        if (strcmp(path, "sample.dds")) {
            return 0;
        }
    } else {
        assert(reads < request_count);
        const BitmapRequest& request = requests[reads++];
        assert(!strcmp(request.path, path));
        if (!request.bitmap) {
            return 0;
        }
        if (g_AssetMode.use_converted) {
            WriteConverted(path, *request.bitmap);
        } else {
            WriteBitmap(path, *request.bitmap);
        }
    }
    HANDLE member = CreateFileA(path, FILE_READ_DATA, FILE_SHARE_READ, 0,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    assert(member != INVALID_HANDLE_VALUE);
    return member;
}

void Reset(const BitmapRequest* files = 0, int count = 0) {
    requests = files;
    request_count = count;
    reads = 0;
    probe_dds = true;
    g_PackageCount = 1;
    open_fixture = OpenFixture;
    memset(&upload, 0, sizeof(upload));
    memset(pixels, 0xcc, sizeof(pixels));
    upload.failed_level = -1;
    g_AssetMode.use_converted = false;
    g_GraphicsDevice.caps.TextureCaps = 0;
    g_BaseMip = 0;
    g_MipLevels = 1;
}

HRESULT WINAPI Lock(IDirect3DTexture9* object, UINT level, D3DLOCKED_RECT* rect,
                    const RECT* region, DWORD flags) {
    assert(object == &texture && !region && !flags);
    assert(level < upload.levels && level < 3 && level == upload.locks);
    ++upload.locks;
    if (level == upload.failed_level) {
        return E_FAIL;
    }
    rect->Pitch = kPitch;
    rect->pBits = pixels[level];
    return D3D_OK;
}

HRESULT WINAPI Unlock(IDirect3DTexture9* object, UINT level) {
    // DDS unlocks the selected level. The bitmap path always unlocks zero.
    assert(object == &texture && level == (upload.dds ? upload.locks - 1 : 0));
    ++upload.unlocks;
    return D3D_OK;
}

ULONG WINAPI Release(IDirect3DTexture9* object) {
    assert(object == &texture);
    ++upload.releases;
    return 0;
}

void Retire(TextureHandle id) {
    assert(id && *g_TextureManager.handles.Lookup(id) == &texture);
    assert(g_TextureManager.Release(id) && upload.releases == 1);
    assert(!g_TextureManager.handles.Lookup(id));
    assert(g_TextureManager.handles.free_slots.size() == 1);
    assert(g_TextureManager.handles.storage.size() == 1);
    assert(reads == request_count);
}

template<class Pixel>
void CheckRows(const Pixel* expected) {
    for (int y = 0; y < 2; ++y) {
        assert(!memcmp(pixels[0] + kPitch * y, expected + 3 * y, 3 * sizeof(Pixel)));
        for (unsigned int x = 3 * sizeof(Pixel); x < kPitch; ++x) {
            assert(pixels[0][kPitch * y + x] == 0xcc);
        }
    }
}

template<class Pixel>
void CheckPixels(unsigned char depth, const void* data, unsigned int size,
                 const Pixel* expected) {
    BitmapView view = {3, 2, 4, depth, size, static_cast<const unsigned char*>(data)};
    BitmapRequest file = {"image.cv2", &view};
    Reset(&file, 1);
    g_AssetMode.use_converted = true;
    unsigned int width = 0, height = 0;
    TextureHandle id = g_TextureManager.Load("image.bmp", &width, &height);
    assert(id && width == 3 && height == 2 && upload.width == 3 && upload.height == 2);
    assert(upload.format == (depth < 24 ? D3DFMT_A1R5G5B5 : D3DFMT_A8R8G8B8));
    assert(upload.creates == 1 && upload.levels == 1 && upload.locks == 1 && upload.unlocks == 1);
    CheckRows(expected);
    Retire(id);
}

void CheckFormats() {
    const unsigned char indexed[] = {1, 2, 3, 0, 3, 2, 1, 0};
    unsigned short indexed_rows[] = {colors[1], colors[2], colors[3], colors[3], colors[2], colors[1]};
    CheckPixels(8, indexed, 0, indexed_rows);
    const unsigned short short_pixels[] = {1, 2, 3, 0, 4, 5, 6, 0};
    const unsigned short pairs[] = {1, 2, 0xcccc, 4, 5, 0xcccc};
    CheckPixels(16, short_pixels, 0, pairs);
    const unsigned int raw[] = {1, 2, 3, 0, 4, 5, 6, 0};
    const unsigned int raw_rows[] = {1, 2, 3, 4, 5, 6};
    CheckPixels(24, raw, 0, raw_rows);
    CheckPixels(32, raw, 0, raw_rows);

    // The first run crosses a row boundary. The final run ends on the last pixel.
    const unsigned char indexed_runs[] = {4, 1, 2, 2};
    unsigned short expanded[] = {colors[1], colors[1], colors[1], colors[1], colors[2], colors[2]};
    CheckPixels(8, indexed_runs, sizeof(indexed_runs), expanded);
    const unsigned char zero_run[] = {0, 1, 4, 2, 2, 3};
    unsigned short zero_rows[] = {colors[1], colors[2], colors[2], colors[2], colors[3], colors[3]};
    CheckPixels(8, zero_run, sizeof(zero_run), zero_rows);
    const unsigned short short_runs[] = {4, 0x8182, 2, 0x8384};
    const unsigned short short_rows[] = {0x8182, 0x8182, 0x8182, 0x8182, 0x8384, 0x8384};
    CheckPixels(16, short_runs, sizeof(short_runs), short_rows);
    const unsigned int long_runs[] = {4, 0xff432100, 2, 0xff654321};
    const unsigned int long_rows[] = {0xff432100, 0xff432100, 0xff432100,
                                      0xff432100, 0xff654321, 0xff654321};
    CheckPixels(24, long_runs, sizeof(long_runs), long_rows);
    CheckPixels(32, long_runs, sizeof(long_runs), long_rows);
}

void CheckMipmaps() {
    const unsigned int raw[] = {1, 2, 3, 4, 5, 6, 7, 8};
    BitmapView view = {4, 2, 4, 32, 0, reinterpret_cast<const unsigned char*>(raw)};
    BitmapRequest fallback[] = {{"image_2.bmp", 0}, {"image_1.bmp", &view}};
    Reset(fallback, 2);
    g_GraphicsDevice.caps.TextureCaps = D3DPTEXTURECAPS_SQUAREONLY;
    g_BaseMip = 2;
    g_MipLevels = 3;
    unsigned int width = 0, height = 0;
    TextureHandle id = g_TextureManager.Load("image.bmp", &width, &height);
    assert(width == 4 && height == 2 && upload.width == 4 && upload.height == 4);
    assert(upload.levels == 1 && upload.locks == 1);
    Retire(id);

    BitmapRequest converted[] = {{"image.cv2", &view}, {"image_1.cv2", &view},
                                 {"image_2.cv2", &view}};
    Reset(converted, 3);
    g_AssetMode.use_converted = true;
    g_MipLevels = 5;
    upload.failed_level = 1;
    id = g_TextureManager.Load("image.bmp", 0, 0);
    assert(upload.levels == 3 && upload.locks == 3 && upload.unlocks == 2);
    assert(!memcmp(pixels[0], raw, 16) && pixels[1][0] == 0xcc && !memcmp(pixels[2], raw, 16));
    Retire(id);

    BitmapRequest partial[] = {{"image_1.bmp", &view}, {"image_2.bmp", 0}};
    Reset(partial, 2);
    g_BaseMip = 1;
    g_MipLevels = 3;
    id = g_TextureManager.Load("image.bmp", &width, 0);
    assert(width == 4 && upload.levels == 1);
    Retire(id);
}

void CheckFailures() {
    BitmapRequest missing[] = {{"missing_1.bmp", 0}, {"missing.bmp", 0}};
    Reset(missing, 2);
    g_BaseMip = 1;
    unsigned int width = 77, height = 88;
    assert(!g_TextureManager.Load("missing.bmp", &width, &height));
    assert(reads == 2 && !upload.creates && width == 77 && height == 88);
    assert(g_TextureManager.handles.free_slots.size() == 1);

    const unsigned char indexed[] = {1, 2, 3, 4};
    BitmapView view = {2, 2, 2, 8, 0, indexed};
    BitmapRequest file = {"missing.bmp", &view};
    Reset(&file, 1);
    upload.create_result = E_FAIL;
    assert(!g_TextureManager.Load(file.path, &width, &height));
    assert(width == 2 && height == 2 && upload.creates == 1 && !upload.locks);
    assert(g_TextureManager.handles.free_slots.size() == 1);
}

void WriteDDS(DWORD format, DWORD flags, DWORD levels, DWORD caps) {
    CFileWriter file("sample.dds");
    assert(file.IsOpen());
    DWORD magic = MAKEFOURCC('D', 'D', 'S', ' ');
    DDSURFACEDESC2 header = {};
    header.dwSize = sizeof(header);
    header.dwWidth = 8;
    header.dwHeight = 4;
    header.dwFlags = flags;
    header.dwLinearSize = 11;
    header.dwMipMapCount = levels;
    header.ddpfPixelFormat.dwFourCC = format;
    header.ddsCaps.dwCaps2 = caps;
    unsigned char payload[48];
    for (int i = 0; i < sizeof(payload); ++i) {
        payload[i] = static_cast<unsigned char>(i + 1);
    }
    assert(file.Write(&magic, sizeof(magic)));
    assert(file.Write(&header, sizeof(header)));
    assert(file.Write(payload, sizeof(payload)));
}

void CheckDDS() {
    const D3DFORMAT formats[] = {D3DFMT_DXT1, D3DFMT_DXT2, D3DFMT_DXT3, D3DFMT_DXT4, D3DFMT_DXT5};
    for (int i = 0; i < 5; ++i) {
        Reset();
        upload.dds = true;
        WriteDDS(formats[i], DDSD_PITCH, 3, 0);
        unsigned int width = 0, height = 0;
        TextureHandle id = g_TextureManager.Load("sample.dds", &width, &height);
        assert(id && width == 8 && height == 4 && upload.format == formats[i]);
        assert(upload.levels == 3 && upload.locks == 3 && upload.unlocks == 3);
        int bytes = i ? 32 : 16;
        assert(pixels[0][0] == 1 && pixels[0][bytes] == 0xcc);
        assert(pixels[1][0] == bytes + 1 && pixels[1][bytes / 4] == 0xcc);
        assert(pixels[2][0] == bytes + bytes / 4 + 1);
        Retire(id);
    }
    Reset();
    upload.dds = true;
    WriteDDS(D3DFMT_DXT1, DDSD_LINEARSIZE, 0, 0);
    TextureHandle id = g_TextureManager.Load("sample.dds", 0, 0);
    assert(upload.levels == 1 && pixels[0][10] == 11 && pixels[0][11] == 0xcc);
    Retire(id);

    Reset();
    upload.create_result = E_OUTOFMEMORY;
    assert(!g_TextureManager.Load("sample.dds", 0, 0));
    assert(upload.creates == 1 && !upload.locks && !reads);

    BitmapRequest missing = {"sample.dds", 0};
    Reset(&missing, 1);
    upload.failed_level = 0;
    assert(!g_TextureManager.Load("sample.dds", 0, 0));
    assert(upload.locks == 1 && !upload.unlocks && !upload.releases && reads == 1);
    Reset(&missing, 1);
    WriteDDS(D3DFMT_DXT1, DDSD_PITCH, 1, DDSCAPS2_CUBEMAP);
    assert(!g_TextureManager.Load("sample.dds", 0, 0) && reads == 1 && !upload.creates);
    Reset(&missing, 1);
    WriteDDS(0, DDSD_PITCH, 1, 0);
    assert(!g_TextureManager.Load("sample.dds", 0, 0) && reads == 1 && !upload.creates);
}

void CheckReaders() {
    {
        CFileWriter file("fragment.bin");
        unsigned char bytes[16] = {};
        assert(file.Write(bytes, sizeof(bytes)));
    }
    ScopedResource input;
    assert(input.Open("fragment.bin") && input.reader->GetSize() == 16);
    g_PackageCount = 1;
    assert(input.Open("member") && input.reader->GetSize() == 12);
    assert(input.reader->Seek(3, FILE_BEGIN) == 3);
    assert(input.reader->Seek(2, FILE_CURRENT) == 5);
    assert(input.reader->Seek(2, FILE_END) == 10);
    assert(input.reader->Seek(3, 99) == 0);
    assert(!input.Open("unknown") && !input.reader);
    assert(DeleteFileA("fragment.bin"));
    g_PackageCount = 0;
}

} // namespace

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9* device, UINT width, UINT height,
                                            UINT levels, DWORD usage, D3DFORMAT format,
                                            D3DPOOL pool, IDirect3DTexture9** result) {
    assert(device == g_GraphicsDevice.device && !usage && pool == D3DPOOL_MANAGED);
    assert(result && !upload.creates);
    upload.width = width;
    upload.height = height;
    upload.levels = levels;
    upload.format = format;
    ++upload.creates;
    if (SUCCEEDED(upload.create_result)) {
        *result = &texture;
    }
    return upload.create_result;
}

int main() {
    AttachDevice();
    IDirect3DTexture9Vtbl api = {};
    api.LockRect = Lock;
    api.UnlockRect = Unlock;
    api.Release = Release;
    texture.lpVtbl = &api;
    g_Palette.colors = static_cast<unsigned char*>(::operator new(256 * sizeof(unsigned short)));
    colors = reinterpret_cast<unsigned short*>(g_Palette.colors);
    for (int i = 0; i < 256; ++i) {
        colors[i] = static_cast<unsigned short>(0x8000 + i);
    }
    CheckReaders();
    CheckFormats();
    CheckMipmaps();
    CheckFailures();
    CheckDDS();
    return 0;
}
