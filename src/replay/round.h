#pragma once

#include "core/card_deck.h"

class CFileReader;
class CFileWriter;

// The file stores player records consecutively. In memory each field is a pair.
struct ReplayRound {
    typedef std::deque<unsigned short> Inputs;

    bool Read(CFileReader* reader);
    void Write(CFileWriter* writer);
    void Append(unsigned short value) {
        inputs.push_back(value);
    }
    unsigned short PopInput(unsigned short* value);
    bool Empty() const;
    void ClearInputs();

    signed char character[2];
    signed char palette[2];
    signed char control_mode[2];
    signed char player_index[2];
    CardDeck deck[2];
    unsigned char control_option[2];
    signed char difficulty;
    signed char stage;
    signed char music;
    unsigned int seed;
    Inputs inputs;
};

TH123_SIZE(ReplayRound, 0x50);
TH123_OFFSET(ReplayRound, deck, 0x08);
TH123_OFFSET(ReplayRound, seed, 0x38);
TH123_OFFSET(ReplayRound, inputs, 0x3c);
