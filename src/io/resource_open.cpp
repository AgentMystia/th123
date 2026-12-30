#include "io/resource_reader.h"
#include "io/package_file.h"

bool ScopedResource::Open(const char* path) {
    delete reader;
    if (g_PackageCount) {
        reader = new CPackageFileReader(path);
    } else {
        reader = new CFileReader(path);
    }
    if (!reader->IsOpen()) {
        delete reader;
        reader = 0;
        return false;
    }
    return true;
}

DWORD CPackageFileReader::GetSize() const {
    return length;
}

DWORD CPackageFileReader::Seek(LONG offset, DWORD method) {
    switch (method) {
    case FILE_BEGIN:
        position = SetFilePointer(handle, origin + offset, 0, FILE_BEGIN) - origin;
        break;
    case FILE_CURRENT:
        position = SetFilePointer(handle, offset, 0, FILE_CURRENT) - origin;
        break;
    case FILE_END:
        position = SetFilePointer(handle, origin + length - offset, 0, FILE_BEGIN) - origin;
        break;
    default:
        return 0;
    }
    return position;
}
