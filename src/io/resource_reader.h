#pragma once

#include "io/file.h"

// A resource may come from a loose file or an archive. Open selects the
// provider. Consumers only use the reader's virtual file operations.
class ResourceReader {
public:
    ResourceReader();
    ~ResourceReader();

    bool Open(const char* path);
    CFileReader* reader;

private:
    ResourceReader(const ResourceReader&);
    ResourceReader& operator=(const ResourceReader&);
};

TH123_SIZE(ResourceReader, 4);
