#pragma once

#define CINTERFACE
#include "../graphics/device_log.h"
#include "../graphics/effect_api.h"
#include "input/font.h"
#include "framework/asset_mode.h"
#include "io/package_file.h"
#include "io/system.h"
#include "texture/bitmap.h"
#include "texture/palette.h"
#ifndef TH123_TEST_LIBPNG
#include "png_fixture.h"
#endif

#include <assert.h>
#include <string.h>

CSystem g_System;

// The graphics object also contains effect setup, unused by the upload path.
void __stdcall GraphicsDevice::Unregister(IRestore*) {
    assert(false);
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9*, const void*, UINT, const D3DXMACRO*,
                                ID3DXInclude*, DWORD, ID3DXEffectPool*, ID3DXEffect**,
                                ID3DXBuffer**) {
    assert(false);
    return E_NOTIMPL;
}

// Reader and bitmap fixtures operate only on files made by these tests.
AssetMode g_AssetMode;
Palette g_Palette;
int g_MipLevels;
int g_BaseMip;
unsigned int g_PackageCount;

static HANDLE (*open_fixture)(const char* path);

HANDLE __stdcall OpenPackageFile(const char* path, DWORD* length, DWORD* origin) throw() {
    assert(g_PackageCount == 1);
    if (open_fixture) {
        HANDLE member = open_fixture(path);
        *origin = 0;
        *length = member ? GetFileSize(member, 0) : 0;
        return member;
    }
    *length = 12;
    *origin = 4;
    if (strcmp(path, "member")) {
        return 0;
    }
    HANDLE handle = CreateFileA("fragment.bin", FILE_READ_DATA, FILE_SHARE_READ, 0,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    assert(handle != INVALID_HANDLE_VALUE);
    assert(SetFilePointer(handle, *origin, 0, FILE_BEGIN) == *origin);
    return handle;
}

bool CPackageFileReader::Read(void* buffer, DWORD count) {
    assert(open_fixture);
    return CFileReader::Read(buffer, count);
}
