#pragma once

#include "sound/direct_sound.h"
#include "sound/stream_source.h"

#include <string>

// The playback request can arrive before the loader has created the buffer.
class BgmBuffer {
public:
    enum State { kPlaying = 0, kStopped = 3 };
    enum { kBufferSize = 0x100000 };

    BgmBuffer();
    ~BgmBuffer();
    void Prepare(std::string path, float master, float level);
    bool Load();
    bool Update();
    void Fade(int duration, int delay, float level, bool release);
    void Sync(BgmBuffer* other);

    std::string path;
    int state;
    bool loaded;
    CDSBuffer output;
    StreamSource source;
    DWORD write_offset;
    DWORD previous_offset;
    DWORD end_offset;
    DWORD play_time;
    DWORD fade_start;
    int fade_duration;
    float level;
    float initial;
    float target;
    float master;
    bool release_after_fade;
    BgmBuffer* previous;
    BgmBuffer* next;

private:
    void WriteBlock();
};

TH123_SIZE(BgmBuffer, 0x1378);
TH123_OFFSET(BgmBuffer, output, 0x24);
TH123_OFFSET(BgmBuffer, source, 0x30);
TH123_OFFSET(BgmBuffer, write_offset, 0x1340);
TH123_OFFSET(BgmBuffer, play_time, 0x134c);
TH123_OFFSET(BgmBuffer, level, 0x1358);
TH123_OFFSET(BgmBuffer, master, 0x1364);
TH123_OFFSET(BgmBuffer, previous, 0x136c);
