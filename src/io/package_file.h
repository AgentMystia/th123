#pragma once

#include "io/file.h"

// Archive entries expose byte offsets relative to the start of a resource.
extern unsigned int g_PackageCount;
HANDLE __stdcall OpenPackageFile(const char* path, DWORD* length, DWORD* origin) throw();

class CPackageFileReader : public CFileReader {
public:
    explicit CPackageFileReader(const char* path) {
        handle = OpenPackageFile(path, &length, &origin);
        position = origin;
        if (handle) {
            offset_tag = static_cast<unsigned char>((origin >> 1) | 0x23);
        }
    }

    virtual bool Read(void* buffer, DWORD bytes);
    virtual DWORD Seek(LONG offset, DWORD method);
    virtual DWORD GetSize() const;

private:
    DWORD length;
    DWORD origin;
    DWORD position;
    unsigned char offset_tag;
};

TH123_SIZE(CPackageFileReader, 0x1c);
