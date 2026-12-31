#pragma once

#include "../graphics/effect_api.h"
#include "../image/design_index_checks.h"
#include "../image/png_fixture.h"
#include "../sound/stream_fixture.h"
#include "core/sound.h"
#include "core/random.h"
#include "io/archive.h"
#include "io/file.h"
#include "io/package_file.h"
#include "io/resource_reader.h"

#include <assert.h>
#include <cstring>

// Keep the startup object and real resource managers. No game assets are used
// and the application test should never request a hardware texture.
int g_MipLevels;
int g_BaseMip;
unsigned int g_PackageCount;
ResourceHandle g_SystemSounds[128];

// Avoid std::vector<unsigned char> here: framework_ltcg.obj defines private
// LTCG-optimized methods for that specialization.
struct ArchiveBuffer {
    unsigned char data[256];
    DWORD size;

    ArchiveBuffer() : size(0) {}
    void Clear() { size = 0; }
    void Push(unsigned char value) {
        assert(size < sizeof(data));
        data[size++] = value;
    }
    void Append(const void* bytes, DWORD count) {
        assert(size + count <= sizeof(data));
        std::memcpy(data + size, bytes, count);
        size += count;
    }
};

static void AppendU32(ArchiveBuffer& out, DWORD value) {
    out.Push(static_cast<unsigned char>(value & 0xff));
    out.Push(static_cast<unsigned char>((value >> 8) & 0xff));
    out.Push(static_cast<unsigned char>((value >> 16) & 0xff));
    out.Push(static_cast<unsigned char>((value >> 24) & 0xff));
}

static void AppendEntry(ArchiveBuffer& table, DWORD origin, DWORD length,
                        const char* name) {
    const unsigned char name_length = static_cast<unsigned char>(std::strlen(name));
    AppendU32(table, origin);
    AppendU32(table, length);
    table.Push(name_length);
    table.Append(name, name_length);
}

static void WriteSyntheticArchive(const char* path, const ArchiveBuffer& raw_table,
                                  const ArchiveBuffer& payload) {
    ArchiveBuffer table = raw_table;
    const DWORD table_size = table.size;
    SeedRandom(table_size + 6);
    for (DWORD i = 0; i < table_size; ++i)
        table.data[i] ^= static_cast<unsigned char>(RandomU32());
    unsigned char key = 0xc5;
    unsigned char step = 0x83;
    for (DWORD i = 0; i < table_size; ++i) {
        table.data[i] ^= key;
        key = static_cast<unsigned char>(key + step);
        step = static_cast<unsigned char>(step + 0x53);
    }

    unsigned short count = 0;
    for (DWORD offset = 0; offset < raw_table.size;) {
        offset += 8;
        const unsigned char len = raw_table.data[offset++];
        offset += len;
        ++count;
    }

    CFileWriter file(path);
    assert(file.IsOpen());
    assert(file.Write(&count, sizeof(count)));
    assert(file.Write(&table_size, sizeof(table_size)));
    if (table_size)
        assert(file.Write(table.data, table_size));
    if (payload.size)
        assert(file.Write(payload.data, payload.size));
}

static void AppendEncodedPayload(ArchiveBuffer& payload, DWORD origin,
                                 const char* text) {
    const unsigned char tag = static_cast<unsigned char>((origin >> 1) | 0x23);
    const size_t length = std::strlen(text);
    for (size_t i = 0; i < length; ++i)
        payload.Push(static_cast<unsigned char>(text[i]) ^ tag);
}

static void CheckPackages() {
    assert(!RegisterArchive("missing_archive.dat"));
    assert(g_PackageCount == 0);

    // '@' (0x40) and '`' (0x60) collide under ResourceKey's ~0x20 mask while
    // comparing unequal under _stricmp.
    const char first_name[] = "data/a@1.bin";
    const char collide_name[] = "data/a`1.bin";
    const char first_text[] = "first!";
    const char collide_text[] = "second!";
    const char override_text[] = "override";

    ArchiveBuffer table1;
    ArchiveBuffer payload1;
    const DWORD header1 = 2 + 4;
    const DWORD len1 = static_cast<DWORD>(std::strlen(first_text));
    const DWORD len2 = static_cast<DWORD>(std::strlen(collide_text));
    AppendEntry(table1, 0, len1, first_name);
    AppendEntry(table1, 0, len2, collide_name);
    const DWORD origin1 = header1 + table1.size;
    const DWORD origin2 = origin1 + len1;
    table1.Clear();
    AppendEntry(table1, origin1, len1, first_name);
    AppendEntry(table1, origin2, len2, collide_name);
    AppendEncodedPayload(payload1, origin1, first_text);
    AppendEncodedPayload(payload1, origin2, collide_text);
    WriteSyntheticArchive("pkg_test_1.dat", table1, payload1);

    assert(RegisterArchive("pkg_test_1.dat"));
    assert(g_PackageCount == 1);

    DWORD length = 0;
    DWORD origin = 0;
    assert(!OpenPackageFile("data/missing.bin", &length, &origin));

    {
        ScopedResource resource;
        assert(resource.Open("DATA/A@1.BIN") && resource.reader->GetSize() == len1);
        char buffer[16];
        std::memset(buffer, 0, sizeof(buffer));
        assert(resource.reader->Read(buffer, sizeof(buffer)));
        assert(std::memcmp(buffer, first_text, len1) == 0);
        assert(!resource.reader->Read(buffer, 1));
    }
    {
        ScopedResource resource;
        assert(resource.Open("data/a`1.bin") && resource.reader->GetSize() == len2);
        char buffer[16];
        std::memset(buffer, 0, sizeof(buffer));
        assert(resource.reader->Read(buffer, len2));
        assert(std::memcmp(buffer, collide_text, len2) == 0);
    }

    // Re-registering the same name replaces archive, length, and origin.
    ArchiveBuffer table2;
    ArchiveBuffer payload2;
    const DWORD len_override = static_cast<DWORD>(std::strlen(override_text));
    AppendEntry(table2, 0, len_override, first_name);
    const DWORD origin_override = header1 + table2.size;
    table2.Clear();
    AppendEntry(table2, origin_override, len_override, first_name);
    AppendEncodedPayload(payload2, origin_override, override_text);
    WriteSyntheticArchive("pkg_test_2.dat", table2, payload2);

    assert(RegisterArchive("pkg_test_2.dat"));
    assert(g_PackageCount == 2);
    {
        ScopedResource resource;
        assert(resource.Open(first_name) && resource.reader->GetSize() == len_override);
        char buffer[16];
        std::memset(buffer, 0, sizeof(buffer));
        assert(resource.reader->Read(buffer, len_override));
        assert(std::memcmp(buffer, override_text, len_override) == 0);
    }
    // Register a third archive to exercise std::vector<std::string> reallocation.
    ArchiveBuffer table3;
    ArchiveBuffer payload3;
    const char third_text[] = "third-archive!";
    const DWORD len_third = static_cast<DWORD>(std::strlen(third_text));
    AppendEntry(table3, 0, len_third, collide_name);
    const DWORD origin_third = header1 + table3.size;
    table3.Clear();
    AppendEntry(table3, origin_third, len_third, collide_name);
    AppendEncodedPayload(payload3, origin_third, third_text);
    WriteSyntheticArchive("pkg_test_3.dat", table3, payload3);

    assert(RegisterArchive("pkg_test_3.dat"));
    assert(g_PackageCount == 3);
    {
        ScopedResource resource;
        assert(resource.Open(collide_name) && resource.reader->GetSize() == len_third);
        char buffer[32];
        std::memset(buffer, 0, sizeof(buffer));
        assert(resource.reader->Read(buffer, len_third));
        assert(std::memcmp(buffer, third_text, len_third) == 0);
    }
    {
        ScopedResource resource;
        assert(resource.Open(first_name) && resource.reader->GetSize() == len_override);
        char buffer[16];
        std::memset(buffer, 0, sizeof(buffer));
        assert(resource.reader->Read(buffer, len_override));
        assert(std::memcmp(buffer, override_text, len_override) == 0);
    }
    {
        ScopedResource missing;
        assert(!missing.Open("data/a~1.bin"));
    }

    assert(DeleteFileA("pkg_test_1.dat"));
    assert(DeleteFileA("pkg_test_2.dat"));
    assert(DeleteFileA("pkg_test_3.dat"));
    // Restore loose-file mode for subsequent resource checks.
    g_PackageCount = 0;
}

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9*, const void*, UINT, const D3DXMACRO*,
                                ID3DXInclude*, DWORD, ID3DXEffectPool*, ID3DXEffect**,
                                ID3DXBuffer**) {
    assert(false);
    return E_NOTIMPL;
}

static void CheckResources() {
    CheckPackages();

    // Exercise both tree rotations, a duplicate key and the visible zero ID.
    design_fixture::CheckIndex("layout.dat");

    // The first missing bitmap grows the texture-slot vector. The second
    // lookup reuses that slot with a different generation.
    CHandleManager<IDirect3DTexture9*>& handles = g_TextureManager.handles;
    for (unsigned i = 1; i <= 2; ++i) {
        assert(!g_TextureManager.Load("missing.bmp", 0, 0));
        assert(handles.generation == i && handles.entries.size() == 1);
        assert(handles.free_slots.size() == 1 && handles.free_slots.front() == 0);
    }
}
