#pragma once

#include "layout.h"

#include <windows.h>

// Own an open file. A successful read can be short, including zero bytes at EOF.
class CFileReader {
public:
    explicit CFileReader(const char* path) {
        handle = CreateFileA(path, FILE_READ_DATA, FILE_SHARE_READ, 0, OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL, 0);
        if (handle == INVALID_HANDLE_VALUE) {
            handle = 0;
        }
    }

    bool IsOpen() const {
        return handle != 0;
    }

    virtual ~CFileReader() {
        if (handle) {
            CloseHandle(handle);
        }
    }

    virtual bool Read(void* buffer, DWORD size) {
        return ReadFile(handle, buffer, size, &transferred, 0) != FALSE;
    }

    // Query only after a read.
    virtual DWORD GetReadSize() const;

    virtual DWORD Seek(LONG offset, DWORD origin);
    virtual DWORD GetSize() const {
        return GetFileSize(handle, 0);
    }

private:
    CFileReader(const CFileReader&);
    CFileReader& operator=(const CFileReader&);

protected:
    CFileReader() : handle(0) {}

    HANDLE handle;
    DWORD transferred;
};

TH123_SIZE(CFileReader, 12);

// Create or truncate the file and hold it exclusively until destruction.
class CFileWriter {
public:
    explicit CFileWriter(const char* path) {
        handle = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (handle == INVALID_HANDLE_VALUE) {
            handle = 0;
        }
    }

    bool IsOpen() const {
        return handle != 0;
    }

    virtual ~CFileWriter() {
        if (handle) {
            CloseHandle(handle);
        }
    }

    virtual bool Write(const void* buffer, DWORD size) {
        return WriteFile(handle, buffer, size, &transferred, 0) != FALSE;
    }

    // Query only after a write.
    virtual DWORD GetWriteSize() const;

    virtual DWORD Seek(LONG offset, DWORD origin);

private:
    CFileWriter(const CFileWriter&);
    CFileWriter& operator=(const CFileWriter&);

    HANDLE handle;
    DWORD transferred;
};

TH123_SIZE(CFileWriter, 12);
