#include "replay/replay.h"
#include "io/ini.h"
#include "io/file.h"
#include "core/character_name.h"

#include <time.h>

void Replay::FormatName(std::string& result, const char* key,
                        const char* player1, const char* player2) {
    time_t now;
    time(&now);
    tm date;
    localtime_s(&date, &now);

    char buffer[MAX_PATH];
    g_Ini.ReadString("replay", key, buffer, MAX_PATH);
    result = buffer;
    // Replacement order matters. In particular, %m is also the start of %min.
    std::string::size_type pos;
    while ((pos = result.find("%h")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_hour);
        result.replace(pos, 2, buffer);
    }
    while ((pos = result.find("%min")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_min);
        result.replace(pos, 4, buffer);
    }
    while ((pos = result.find("%sec")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_sec);
        result.replace(pos, 4, buffer);
    }
    while ((pos = result.find("%y")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_year % 100);
        result.replace(pos, 2, buffer);
    }
    while ((pos = result.find("%m")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_mon + 1);
        result.replace(pos, 2, buffer);
    }
    while ((pos = result.find("%d")) != std::string::npos) {
        wsprintfA(buffer, "%02d", date.tm_mday);
        result.replace(pos, 2, buffer);
    }
    if (player1) {
        while ((pos = result.find("%p1")) != std::string::npos) {
            result.replace(pos, 3, player1);
        }
    }
    // Mode 7 shares the story filename template but still expands the second player.
    if (player2 && header.mode != 0) {
        while ((pos = result.find("%p2")) != std::string::npos) {
            result.replace(pos, 3, player2);
        }
    }
    while ((pos = result.find("%c1")) != std::string::npos) {
        if (header.mode == 0) {
            wsprintfA(buffer, "%s_story", CharacterName(rounds[0].character[0]));
            result.replace(pos, 3, buffer);
        } else {
            result.replace(pos, 3, CharacterName(rounds[0].character[0]));
        }
    }
    if (header.mode != 0) {
        while ((pos = result.find("%c2")) != std::string::npos) {
            result.replace(pos, 3, CharacterName(rounds[0].character[1]));
        }
    }
}

int Replay::MakePath(char* dest, const char* player1, const char* player2) {
    // This otherwise unused string also appears in the original exception cleanup.
    std::string section = "Replay";
    std::string base = "";
    std::string suffix = ".rep";
    bool use_default = true;
    if (g_Ini.Open("configex123.ini")) {
        if (header.mode == 0 || header.mode == 7) {
            FormatName(base, "file_story", player1, player2);
        } else {
            FormatName(base, "file_vs", player1, player2);
        }
        if (!base.empty()) {
            use_default = false;
        }
        base = "replay\\" + base;
    }

    char buffer[MAX_PATH];
    if (use_default) {
        time_t now;
        time(&now);
        tm date;
        localtime_s(&date, &now);
        if (header.mode == 0 || header.mode == 7) {
            wsprintfA(buffer, "replay\\story\\%02d%02d%02d_%02d%02d_%s_story",
                      date.tm_year % 100, date.tm_mon + 1, date.tm_mday, date.tm_hour, date.tm_min,
                      CharacterName(rounds[0].character[0]));
        } else {
            wsprintfA(buffer, "replay\\%02d%02d%02d_%02d%02d_%s_%s",
                      date.tm_year % 100, date.tm_mon + 1, date.tm_mday, date.tm_hour, date.tm_min,
                      CharacterName(rounds[0].character[0]), CharacterName(rounds[0].character[1]));
        }
        base = buffer;
    }

    // Try the bare name first. The first collision gets the suffix _0.rep.
    int index = 0;
    for (;;) {
        wsprintfA(dest, "%s%s", base.c_str(), suffix.c_str());
        CFileReader reader(dest);
        if (!reader.IsOpen()) {
            break;
        }
        wsprintfA(buffer, "_%d.rep", index);
        suffix = buffer;
        ++index;
    }
    return 0;
}
