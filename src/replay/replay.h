#pragma once

#include "core/critical_section.h"
#include "input/input_manager.h"
#include "replay/round.h"

#include <string>
#include <vector>

struct MatchSetup;

// Written in a single block after the four-byte version.
struct ReplayHeader {
    unsigned char unknown_00[2];
    unsigned char month;
    unsigned char day;
    unsigned char mode;
    unsigned char unknown_05[2];
    signed char count;
    signed char players;
    unsigned char unknown_09;
};

TH123_SIZE(ReplayHeader, 10);
TH123_OFFSET(ReplayHeader, players, 8);

class Replay {
public:
    Replay();
    void Initialize(signed char count, signed char mode);

    // The caller must choose an existing round. Capture and restore select it.
    void CaptureRound(signed char round, MatchSetup* match);
    void RestoreRound(signed char round, MatchSetup* match);
    // This handoff assumes that a participating second player has a first player.
    void BeginRound(signed char round, MatchSetup* match);

    BattleController* PlaybackController(int player) {
        return (header.players & (1 << player)) ? &playback_controllers[player] : 0;
    }

    void PushInput(unsigned short value);
    // Scenario playback looks ahead without consuming the stored frame number.
    unsigned short PeekInput(unsigned short* value);
    void CopyInputs(ReplayRound::Inputs& dest);
    void ClearInputs();

    unsigned int InputCount() {
        lock.Enter();
        const unsigned int count = current->inputs.size();
        lock.Leave();
        return count;
    }
    void RecordFrame();
    void PlayFrame();
    bool Finished();

    // Load accepts the complete, trusted files expected by the game.
    unsigned int ReadVersion(const char* path) const;
    bool Load(const char* path);
    void Save(const char* path);

    // Both naming methods expect the first round to have been captured.
    // The caller supplies a MAX_PATH buffer for a path that fits the game limit.
    void FormatName(std::string& result, const char* key,
                    const char* player1, const char* player2);
    int MakePath(char* dest, const char* player1, const char* player2);

    CInputManagerEx* sources[2];
    CInputManagerEx playback[2];
    BattleController playback_controllers[2];
    ReplayHeader header;
    std::vector<ReplayRound> rounds;
    ReplayRound* current;
    std::string filename;
    CCriticalSection lock;
    signed char last_round;
    signed char playback_round;
    unsigned char unknown_142[6];

private:
    unsigned short ReadInput();
    void AttachPlayback(MatchSetup* match, int player);
};

TH123_OFFSET(Replay, playback, 0x08);
TH123_OFFSET(Replay, playback_controllers, 0xd8);
TH123_OFFSET(Replay, header, 0xe8);
TH123_OFFSET(Replay, rounds, 0xf4);
TH123_OFFSET(Replay, current, 0x104);
TH123_OFFSET(Replay, filename, 0x108);
TH123_OFFSET(Replay, lock, 0x124);
TH123_OFFSET(Replay, last_round, 0x140);

extern Replay g_Replay;
Replay* CurrentReplay();
