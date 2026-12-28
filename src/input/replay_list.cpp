#include "input/file_list.h"
#include "io/game_config.h"
#include "replay/replay.h"
#include <windows.h>

CReplayList::CReplayList() {
    pattern = "*.rep";
    root = current = "replay";
    max_bytes = 36;
    include_directories = true;
}

size_t CReplayList::AppendLabel(std::string& text, Names::iterator item) {
    std::string name = *item;
    if (directories[item - names.begin()]) {
        text += "<color 40FF40>";
        text += name;
        text += "</color>";
    } else {
        char path[MAX_PATH];
        wsprintfA(path, "%s/%s", current.c_str(), name.c_str());
        unsigned version = CurrentReplay()->ReadVersion(path);
        if (!IsStandalone()) {
            version &= 0xffff;
        }
        if (version != GameVersion()) {
            text += "<color 404040>";
            TrimName(name);
            text += name;
            text += "</color>";
        } else {
            TrimName(name);
            text += name;
        }
    }
    return name.size();
}
