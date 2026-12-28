#include "io/file.h"

DWORD CFileReader::GetReadSize() const {
    return transferred;
}

DWORD CFileReader::Seek(LONG offset, DWORD origin) {
    return SetFilePointer(handle, offset, 0, origin);
}

DWORD CFileReader::GetSize() const {
    return GetFileSize(handle, 0);
}

DWORD CFileWriter::GetWriteSize() const {
    return transferred;
}

DWORD CFileWriter::Seek(LONG offset, DWORD origin) {
    return SetFilePointer(handle, offset, 0, origin);
}
