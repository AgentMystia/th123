#pragma once

#include "io/file.h"

// A resource may come from a loose file or an archive. Open selects the
// provider. Consumers only use the reader's virtual file operations.
class ScopedResource {
public:
    ScopedResource() : reader(0) {}
    ~ScopedResource() { delete reader; }

    bool Open(const char* path);
    CFileReader* reader;

private:
    ScopedResource(const ScopedResource&);
    ScopedResource& operator=(const ScopedResource&);
};

// Some callers share the out-of-line constructor and destructor.
class ResourceReader : public ScopedResource {
public:
    ResourceReader();
    ~ResourceReader();
};

TH123_SIZE(ScopedResource, 4);
TH123_SIZE(ResourceReader, 4);
