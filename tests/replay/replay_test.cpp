#include "replay/replay.h"
#include "battle/match_setup.h"
#include "core/character_name.h"
#include "game/mode.h"
#include "game/save_replay.h"
#include "input/profile.h"
#include "../support/profile_graphics.h"
#include "input/direct_input.h"
#include "input/controls.h"
#include "io/game_config.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#pragma comment(lib, "imagehlp.lib")

DirectInput g_DirectInput;
signed char g_PlayerDevices[2] = { kNoDevice, kNoDevice };
CInputManager* g_PlayerInputs[2] = {};

// The saved decks come from the match. Reading a character's default CSV
// during playback would incorrectly depend on the installed game data.
CardDeck* PlayerProfile::LoadDefaultDeck(CardDeck*, int) {
    assert(false);
    return 0;
}

// Supply the static CRT clock only in this executable. The production object
// still calls time() and localtime_s(). 2024-02-29 at noon UTC.
extern "C" __time64_t __cdecl _time64(__time64_t* out) {
    const __time64_t fixed = 1709208000;
    if (out) {
        *out = fixed;
    }
    return fixed;
}

static const char kPath[] = "replay/test.rep";

// Independent little-endian expectations for two rounds. The header omits the
// year. Decks and inputs have 32-bit counts and 16-bit elements.
static const unsigned char kExpected[] = {
    0xd2, 0, 1, 0,
    0, 0, 2, 29, 3, 0, 0, 2, 3, 0,

    12, 2, 2, 0, 0, 0, 0x34, 0x12, 0xfe, 0xff, 0, 2, 1,
    18, 4, 1, 0, 0, 0, 0, 1, 1, 3, 0,
    2, 9, 6, 0x78, 0x56, 0x34, 0x12,
    4, 0, 0, 0, 0x14, 0x80, 0x09, 0, 0x14, 0, 0x06, 2,

    12, 2, 0, 0, 0, 0, 0, 2, 0,
    18, 4, 1, 0, 0, 0, 0, 1, 1, 3, 0,
    2, 5, 6, 0x33, 0x44, 0x55, 0x66,
    0, 0, 0, 0
};

static void CheckFile() {
    FILE* file = fopen(kPath, "rb");
    assert(file);
    for (size_t i = 0; i < sizeof(kExpected); ++i) {
        assert(fgetc(file) == kExpected[i]);
    }
    assert(fgetc(file) == EOF && feof(file));
    assert(fclose(file) == 0);
}

static void CheckHandoff(Replay& replay) {
    CInputManagerEx sources[2];
    BattleController controllers[] = { { &sources[0], 1 }, { &sources[1], 0 } };
    MatchSetup match = {};
    match.players[0].controller = &controllers[0];
    match.players[1].controller = &controllers[1];
    replay.Initialize(1, 3);
    replay.BeginRound(0, &match);
    assert(replay.header.players == 3);
    for (int i = 0; i < 2; ++i) {
        assert(replay.sources[i] == &sources[i]);
        assert(replay.playback[i].playback && replay.playback[i].input == 0);
        assert(match.players[i].controller == &replay.playback_controllers[i]);
        assert(match.players[i].controller->control_option == 1);
        assert(replay.current->control_option[i] == 1 - i);
    }
    match.players[0].controller = &controllers[0];
    match.players[1].controller = 0;
    replay.BeginRound(0, &match);
    assert(replay.header.players == 1 && !match.players[1].controller);
    assert(!replay.sources[1]);
    replay.sources[0] = 0;
}

static void Record(Replay& replay) {
    CInputManagerEx sources[2];
    BattleController controllers[2] = { { &sources[0], 1 }, { &sources[1], 0 } };
    MatchSetup match;
    match.difficulty = 2;
    match.stage = 9;
    match.music = 6;
    match.seed = 0x12345678;
    for (int i = 0; i < 2; ++i) {
        PlayerInfo& player = match.players[i];
        player.character = 12 + 6 * i;
        player.palette = 2 + 2 * i;
        player.player_index = i;
        player.control_mode = i + 2;
        player.controller = &controllers[i];
    }
    match.players[0].deck.push_back(0x1234);
    match.players[0].deck.push_back(-2);
    match.players[1].deck.push_back(0x100);

    replay.Initialize(3, 3);
    replay.Initialize(0, 5);
    assert(replay.rounds.size() == 3 && replay.header.mode == 3);
    replay.CaptureRound(0, &match);
    assert(replay.sources[0] == &sources[0] && replay.sources[1] == &sources[1]);
    assert(replay.current == &replay.rounds[0]);
    sources[0].output = 0x0c14;
    sources[1].output = 0x0c09;
    SetKeyHeld(DIK_F1, 1);
    replay.RecordFrame();
    ReplayRound::Inputs copy;
    replay.CopyInputs(copy);
    assert(copy.size() == 2 && copy[0] == 0x8014 && copy[1] == 9);
    copy[0] = 7;
    SetKeyHeld(DIK_F1, 2);
    sources[1].output = 0x0206;
    replay.RecordFrame();
    replay.CopyInputs(copy);
    replay.CopyInputs(copy);
    assert(copy.size() == 4 && copy[0] == 7 && copy[1] == 9);
    assert(copy[2] == 0x14 && copy[3] == 0x206);

    match.players[0].deck.clear();
    controllers[0].control_option = 0;
    match.stage = 5;
    match.seed = 0x66554433;
    replay.CaptureRound(1, &match);
    assert(replay.last_round == 1 && replay.current->Empty());
    replay.CaptureRound(-1, &match);
    assert(replay.current == &replay.rounds[1]);

    replay.Save(kPath);
    assert(replay.header.count == 2 && replay.header.players == 3);
    CheckFile();
    replay.sources[0] = replay.sources[1] = 0;
}

static void CheckPath(Replay& replay, const char* expected) {
    char path[MAX_PATH];
    assert(replay.MakePath(path, "Left", "Right") == 0);
    assert(strcmp(path, expected) == 0);
}

static void CheckNames(Replay& replay) {
    g_CharacterNames[12] = "left_char";
    g_CharacterNames[18] = "right_char";
    CheckPath(replay, "replay\\240229_1200_left_char_right_char.rep");
    replay.header.mode = 0;
    CheckPath(replay, "replay\\story\\240229_1200_left_char_story.rep");

    FILE* file = fopen("configex123.ini", "wb");
    assert(file);
    assert(fputs("[replay]\r\n"
                 "file_story=%c1_%p1_%c2_%p2\r\n"
                 "file_vs=%y%m%d_%h%min%sec_%p1(%c1)-%p2(%c2)_%p1\r\n", file) >= 0);
    assert(fclose(file) == 0);
    CheckPath(replay, "replay\\left_char_story_Left_%c2_%p2.rep");
    replay.header.mode = 7;
    CheckPath(replay, "replay\\left_char_Left_right_char_Right.rep");
    replay.header.mode = 3;
    const char* first = "replay\\240229_120000_Left(left_char)-Right(right_char)_Left.rep";
    const char* second = "replay\\240229_120000_Left(left_char)-Right(right_char)_Left_0.rep";
    CheckPath(replay, first);

    g_PlayerProfiles[0].display_name = "Left";
    g_PlayerProfiles[1].display_name = "Right";
    SetReplayMode(0);
    SaveCurrentReplay();
    assert(GetFileAttributesA(first) == INVALID_FILE_ATTRIBUTES);
    SetReplayMode(1);
    SaveCurrentReplay();
    assert(replay.ReadVersion(first) == 0x100d2);
    CheckPath(replay, second);
    SaveCurrentReplay();
    assert(replay.ReadVersion(second) == 0x100d2);
    CheckPath(replay, "replay\\240229_120000_Left(left_char)-Right(right_char)_Left_1.rep");
    SetReplayMode(0);
}

static void Play(Replay& replay) {
    assert(replay.ReadVersion(kPath) == 0x100d2);
    replay.playback[0].input = replay.playback[1].input = 1;
    assert(replay.Load(kPath));
    assert(replay.filename == kPath && replay.rounds.size() == 2);
    assert(replay.header.month == 2 && replay.header.day == 29);
    assert(replay.last_round == 1 && replay.header.mode == 3);

    MatchSetup restored;
    replay.RestoreRound(0, &restored);
    assert(restored.seed == 0x12345678 && restored.difficulty == 2);
    assert(restored.stage == 9 && restored.music == 6);
    for (int i = 0; i < 2; ++i) {
        PlayerInfo& player = restored.players[i];
        assert(player.character == 12 + 6 * i && player.palette == 2 + 2 * i);
        assert(player.player_index == i && player.control_mode == i + 2);
        assert(player.controller == &replay.playback_controllers[i]);
        assert(player.controller->control_option == 1 - i);
        assert(player.controller->manager == &replay.playback[i]);
        assert(replay.playback[i].playback && replay.playback[i].input == 0);
    }
    assert(restored.players[0].deck.size() == 2);
    assert(restored.players[0].deck[0] == 0x1234 && restored.players[0].deck[1] == -2);
    assert(restored.players[1].deck.size() == 1 && restored.players[1].deck[0] == 0x100);
    assert(replay.current->inputs.size() == 4 && !replay.Finished());
    unsigned short word;
    for (int frame = 1; frame <= 2; ++frame) {
        const unsigned short next = frame == 1 ? 0x8014 : 0x14;
        assert(replay.PeekInput(&word) == next && word == next);
        assert(replay.PeekInput(&word) == next && word == next);
        assert(replay.current->inputs.size() == size_t((3 - frame) * 2));
        replay.PlayFrame();
        assert(KeyPressed(DIK_F1) == (frame == 1));
        assert(replay.playback[0].input == 0x14);
        assert(replay.playback[1].input == (frame == 1 ? 9 : 0x206));
        for (int i = 0; i < 2; ++i) {
            CInputManagerEx& manager = replay.playback[i];
            manager.Update();
            assert(manager.output == manager.input);
        }
        assert(replay.playback[0].held.horizontal == -frame);
        assert(replay.playback[0].held.buttons[0] == static_cast<unsigned>(frame));
        assert(replay.playback[1].held.vertical == (frame == 1 ? -1 : 1));
        assert(replay.playback[1].held.horizontal == (frame == 1 ? 1 : -1));
    }
    assert(replay.current->Empty());
    assert(!replay.Finished()); // Another round follows this empty queue.
    word = 0xffff;
    assert(replay.PeekInput(&word) == 0 && !word && replay.current->Empty());
    replay.PushInput(0);
    assert(replay.PeekInput(&word) == 0 && !word && !replay.current->Empty());
    assert(replay.current->PopInput(&word) == 0 && word == 0);
    assert(replay.current->Empty());
    assert(replay.current->PopInput(&word) == 0 && word == 0);
    replay.RestoreRound(1, &restored);
    assert(replay.playback_round == 1 && replay.current->Empty());
    assert(replay.Finished());
    replay.PushInput(0);
    assert(!replay.Finished());
    replay.PlayFrame();
    assert(replay.Finished());
    assert(restored.stage == 5 && restored.seed == 0x66554433);
    assert(restored.players[0].deck.empty());
    assert(restored.players[0].controller->control_option == 0);
    replay.header.players = 2;
    replay.RestoreRound(1, &restored);
    assert(!restored.players[0].controller && restored.players[1].controller);
}

static void CheckFunctionKeys(Replay& replay) {
    const unsigned char keys[] = { DIK_F7, DIK_F6, DIK_F5, DIK_F3, DIK_F2, DIK_F1 };
    CInputManagerEx source;
    source.output = 0xffff;
    replay.sources[0] = &source;
    replay.header.players = 1;
    replay.playback[1].input = 7;
    SetKeyHeld(DIK_F4, 1);
    for (unsigned int flags = 0; flags < 64; ++flags) {
        for (int i = 0; i < 6; ++i) {
            SetKeyHeld(keys[i], (flags >> i) & 1);
        }
        replay.RecordFrame();
        assert(replay.current->inputs.size() == 1);
        assert(replay.current->inputs.front() == (0x3ff | (flags << 10)));
        for (int i = 0; i < 6; ++i) {
            SetKeyHeld(keys[i], 2);
        }
        replay.PlayFrame();
        assert(replay.current->Empty());
        assert(replay.playback[0].input == 0x3ff && replay.playback[1].input == 7);
        for (int i = 0; i < 6; ++i) {
            assert(g_Keyboard.held[keys[i]] == ((flags >> i) & 1));
        }
        assert(KeyPressed(DIK_F4));
    }
    replay.sources[0] = 0;
    replay.RecordFrame();
    assert(replay.current->Empty());
    replay.PlayFrame();
    assert(replay.playback[0].input == 0);
}

static void CheckCompatibility(Replay& replay) {
    SetStandalone(false);
    assert(replay.Load(kPath));
    replay.rounds[0].ClearInputs();
    assert(replay.rounds[0].Empty());
    FILE* file = fopen(kPath, "r+b");
    assert(file && fseek(file, 2, SEEK_SET) == 0);
    assert(fputc(0, file) == 0 && fclose(file) == 0);
    assert(replay.ReadVersion(kPath) == 0xd2 && replay.Load(kPath));
    SetStandalone(true);
    assert(!replay.Load(kPath) && replay.filename.empty());
}

int main() {
    assert(_putenv_s("TZ", "UTC0") == 0);
    _tzset();
    SetStandalone(true);
    assert(CurrentReplay() == &g_Replay);
    assert(g_Replay.ReadVersion(kPath) == 0xffffffffu);
    assert(!g_Replay.Load(kPath) && g_Replay.filename.empty());
    assert(GetFileAttributesA("configex123.ini") == INVALID_FILE_ATTRIBUTES);
    assert(GetFileAttributesA("replay") == INVALID_FILE_ATTRIBUTES);
    CheckHandoff(g_Replay);
    Record(g_Replay);
    CheckNames(g_Replay);
    Play(g_Replay);
    CheckFunctionKeys(g_Replay);
    CheckCompatibility(g_Replay);
    return 0;
}
