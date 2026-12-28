#include "replay/replay.h"
#include "io/file.h"
#include "io/game_config.h"

bool Replay::Load(const char* path) {
    std::string location = "";
    location += path;
    CFileReader reader(location.c_str());
    if (!reader.IsOpen()) {
        filename = "";
        return false;
    }

    filename = path;
    unsigned int version;
    reader.Read(&version, sizeof(version));
    if (!IsStandalone()) {
        version &= 0xffff;
    }
    if (version != GameVersion()) {
        filename = "";
        return false;
    }

    reader.Read(&header, sizeof(header));
    last_round = header.count - 1;
    rounds.clear();
    rounds.assign(header.count, ReplayRound());
    for (int i = 0; i < header.count; ++i) {
        if (!rounds[i].Read(&reader)) {
            return false;
        }
    }

    playback[0].playback = true;
    playback[0].input = 0;
    playback[1].playback = true;
    playback[1].input = 0;
    return true;
}

void Replay::Initialize(signed char count, signed char mode) {
    if (count > 0) {
        header.mode = mode;
        last_round = 0;
        rounds.clear();
        rounds.assign(count, ReplayRound());
    }
}
