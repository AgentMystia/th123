#include "io/archive.h"

bool MountArchive(const char* path) {
    return RegisterArchive(path);
}
