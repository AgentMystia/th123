#include "replay/replay.h"
#include "io/file.h"
#include "io/system.h"
#include "io/game_config.h"

#include <imagehlp.h>
#include <mbstring.h>
#include <time.h>

void Replay::Save(const char* path) {
    char directory[MAX_PATH];
    char filename[MAX_PATH];
    g_System.SplitPath(path, directory, filename);
    unsigned char* folder = reinterpret_cast<unsigned char*>(directory);
    unsigned char* slash;
    while ((slash = _mbschr(folder, '/')) != 0) {
        *slash = '\\';
    }
    // The original makes the same search a second time after checking the first dot.
    unsigned char* dot = _mbschr(folder, '.');
    if (dot) {
        if (dot[1] == '.' && dot[2] == '\\') {
            return;
        }
        dot = _mbschr(folder, '.');
    }
    if (!MakeSureDirectoryPathExists(directory)) {
        return;
    }

    CFileWriter writer(path);
    unsigned int version = GameVersion();
    writer.Write(&version, sizeof(version));

    time_t now;
    time(&now);
    tm date;
    localtime_s(&date, &now);
    header.day = date.tm_mday;
    header.month = date.tm_mon + 1;
    header.count = last_round + 1;
    header.players = (sources[0] != 0) + 2 * (sources[1] != 0);
    writer.Write(&header, sizeof(header));

    for (int i = 0; i < header.count; ++i) {
        rounds[i].Write(&writer);
    }
}
