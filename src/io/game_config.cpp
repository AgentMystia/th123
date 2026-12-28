#include "io/game_config.h"
#include "io/file.h"

GameConfig::GameConfig() {
    player_one = "Profile1P.dat";
    player_two = "Profile2P.dat";
    host_port = 10800;
    address[0] = 192;
    address[1] = 168;
    address[2] = 0;
    address[3] = 1;
    client_port = 10800;
    history.clear();
    unknown_5c = 1;
    unknown_5d = 1;
    unknown_5e = 1;
    unknown_60 = 1;
    difficulty = 1;
    music_volume = 100;
    sound_volume = 100;
    fullscreen = false;
    frame_skip = 0;
    show_fps = false;
    replay_save_mode = 4;
}

void GameConfig::Save() {
    CFileWriter writer("config123.dat");
    unsigned int version = GameVersion();
    writer.Write(&version, sizeof(version));
    unsigned int length;
    for (int player = 0; player < 2; ++player) {
        length = profiles[player].size() > MAX_PATH ? MAX_PATH : profiles[player].size();
        writer.Write(&length, sizeof(length));
        if (length) {
            writer.Write(profiles[player].c_str(), length);
        }
    }
    writer.Write(&host_port, sizeof(host_port));
    for (int i = 0; i < 4; ++i) {
        writer.Write(&address[i], sizeof(address[i]));
    }
    writer.Write(&client_port, sizeof(client_port));

    unsigned int count = history.size() > 10 ? 10 : history.size();
    writer.Write(&count, sizeof(count));
    for (unsigned int i = 0; i < count; ++i) {
        length = history[i].size() > 1024 ? 1024 : history[i].size();
        writer.Write(&length, sizeof(length));
        if (length) {
            writer.Write(history[i].c_str(), length);
        }
    }

    writer.Write(&unknown_5c, sizeof(unknown_5c));
    writer.Write(&unknown_5d, sizeof(unknown_5d));
    writer.Write(&unknown_5e, sizeof(unknown_5e));
    writer.Write(&unknown_60, sizeof(unknown_60));
    writer.Write(&difficulty, sizeof(difficulty));
    writer.Write(&music_volume, sizeof(music_volume));
    writer.Write(&sound_volume, sizeof(sound_volume));
    writer.Write(&fullscreen, sizeof(fullscreen));
    writer.Write(&frame_skip, sizeof(frame_skip));
    writer.Write(&show_fps, sizeof(show_fps));
    writer.Write(&replay_save_mode, sizeof(replay_save_mode));
}

bool GameConfig::Load() {
    CFileReader reader("config123.dat");
    if (!reader.IsOpen()) {
        return false;
    }
    unsigned int version;
    char buffer[1024];
    reader.Read(&version, sizeof(version));

    unsigned int length;
    for (int player = 0; player < 2; ++player) {
        reader.Read(&length, sizeof(length));
        memset(buffer, 0, MAX_PATH);
        if (length) {
            reader.Read(buffer, length);
            profiles[player] = buffer;
        }
    }

    reader.Read(&host_port, sizeof(host_port));
    for (int i = 0; i < 4; ++i) {
        reader.Read(&address[i], sizeof(address[i]));
    }
    reader.Read(&client_port, sizeof(client_port));

    unsigned int count;
    reader.Read(&count, sizeof(count));
    for (unsigned int i = 0; i < count; ++i) {
        reader.Read(&length, sizeof(length));
        if (length > 1024) {
            length = 1024;
        }
        memset(buffer, 0, sizeof(buffer));
        if (length) {
            reader.Read(buffer, length);
            history.push_back(buffer);
        }
    }

    reader.Read(&unknown_5c, sizeof(unknown_5c));
    reader.Read(&unknown_5d, sizeof(unknown_5d));
    reader.Read(&unknown_5e, sizeof(unknown_5e));
    reader.Read(&unknown_60, sizeof(unknown_60));
    reader.Read(&difficulty, sizeof(difficulty));
    reader.Read(&music_volume, sizeof(music_volume));
    reader.Read(&sound_volume, sizeof(sound_volume));
    reader.Read(&fullscreen, sizeof(fullscreen));
    reader.Read(&frame_skip, sizeof(frame_skip));
    reader.Read(&show_fps, sizeof(show_fps));
    reader.Read(&replay_save_mode, sizeof(replay_save_mode));
    return true;
}
