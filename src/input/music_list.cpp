#include "input/menu_music.h"
#include "input/progress.h"
#include "io/csv.h"
#include "io/game_config.h"

void MusicList::Refresh() {
    names.clear();
    paths.clear();
    unknown_c8.clear();
    Csv csv;
    if (IsStandalone()) {
        csv.Load("data/csv/system/music_limit.csv");
    } else {
        csv.Load("data/csv/system/music.csv");
    }
    do {
        std::string title, path;
        csv.ReadString(path);
        paths.push_back(path);
        csv.ReadString(title);
        if (GetGameProgress()->HasHeardTrack(path.c_str())) {
            names.push_back(title);
        } else {
            names.push_back("<color 808080>？？？？？？？？</color>");
        }
    } while (csv.NextRow());
    BuildLabels();
}
