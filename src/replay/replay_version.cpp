#include "replay/replay.h"
#include "io/file.h"

#include <string>

Replay* CurrentReplay() {
    return &g_Replay;
}

unsigned int Replay::ReadVersion(const char* path) const {
    std::string filename = "";
    filename += path;
    CFileReader reader(filename.c_str());
    if (!reader.IsOpen()) {
        return static_cast<unsigned int>(-1);
    }
    unsigned int version;
    reader.Read(&version, sizeof(version));
    return version;
}
