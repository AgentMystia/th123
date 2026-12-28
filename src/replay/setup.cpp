#include "replay/replay.h"
#include "battle/match_setup.h"

void Replay::CaptureRound(signed char round, MatchSetup* match) {
    if (round < 0 || round > static_cast<signed char>(rounds.size())) {
        return;
    }

    current = &rounds[round];
    for (int i = 0; i < 2; ++i) {
        current->character[i] = static_cast<signed char>(match->players[i].character);
        current->palette[i] = match->players[i].palette;
        current->deck[i] = match->players[i].deck;
        current->player_index[i] = match->players[i].player_index;
        current->control_mode[i] = match->players[i].control_mode;
        if (match->players[i].controller) {
            current->control_option[i] = match->players[i].controller->control_option;
            sources[i] = match->players[i].controller->manager;
        } else {
            sources[i] = 0;
        }
    }
    current->difficulty = static_cast<signed char>(match->difficulty);
    current->stage = match->stage;
    current->music = match->music;
    current->seed = match->seed;
    last_round = round > last_round ? round : last_round;
}

void Replay::RestoreRound(signed char round, MatchSetup* match) {
    if (round < 0 || round > static_cast<signed char>(rounds.size())) {
        return;
    }

    current = &rounds[round];
    playback_round = round;
    for (int i = 0; i < 2; ++i) {
        match->players[i].character = current->character[i];
        match->players[i].palette = current->palette[i];
        match->players[i].deck = current->deck[i];
        match->players[i].player_index = current->player_index[i];
        match->players[i].control_mode = current->control_mode[i];
        if (header.players & (1 << i)) {
            playback_controllers[i].control_option = current->control_option[i];
            match->players[i].controller = PlaybackController(i);
        } else {
            match->players[i].controller = 0;
        }
    }
    match->difficulty = current->difficulty;
    match->stage = current->stage;
    match->music = current->music;
    match->seed = current->seed;
}

inline void Replay::AttachPlayback(MatchSetup* match, int player) {
    playback[player].playback = true;
    playback[player].input = 0;
    if (match->players[player].controller) {
        // Both assignments in the original use the first player's option here.
        playback_controllers[player].control_option = match->players[0].controller->control_option;
        match->players[player].controller = &playback_controllers[player];
    } else {
        match->players[player].controller = 0;
    }
}

void Replay::BeginRound(signed char round, MatchSetup* match) {
    header.players = (match->players[0].controller != 0) + 2 * (match->players[1].controller != 0);
    CaptureRound(round, match);
    AttachPlayback(match, 0);
    AttachPlayback(match, 1);
}
