#include "replay/round.h"
#include "io/file.h"

void ReplayRound::Write(CFileWriter* writer) {
    unsigned int count;
    for (int i = 0; i < 2; ++i) {
        writer->Write(&character[i], 1);
        writer->Write(&palette[i], 1);
        count = deck[i].size();
        writer->Write(&count, sizeof(count));
        for (CardDeck::iterator it = deck[i].begin(), end = deck[i].end(); it != end; ++it) {
            writer->Write(&*it, sizeof(*it));
        }
        writer->Write(&player_index[i], 1);
        writer->Write(&control_mode[i], 1);
        writer->Write(&control_option[i], 1);
    }
    writer->Write(&difficulty, 1);
    writer->Write(&stage, 1);
    writer->Write(&music, 1);
    writer->Write(&seed, sizeof(seed));
    count = inputs.size();
    writer->Write(&count, sizeof(count));
    for (Inputs::iterator it = inputs.begin(), end = inputs.end(); it != end; ++it) {
        writer->Write(&*it, sizeof(*it));
    }
}

unsigned short ReplayRound::PopInput(unsigned short* value) {
    if (!inputs.empty()) {
        *value = inputs.front();
        inputs.pop_front();
    } else {
        *value = 0;
    }
    return *value;
}

bool ReplayRound::Empty() const {
    // VC8 emits a different return sequence for a direct return of empty().
    if (inputs.empty()) {
        return true;
    }
    return false;
}

void ReplayRound::ClearInputs() {
    inputs.clear();
}

bool ReplayRound::Read(CFileReader* reader) {
    unsigned int count;
    for (int i = 0; i < 2; ++i) {
        reader->Read(&character[i], 1);
        reader->Read(&palette[i], 1);
        reader->Read(&count, sizeof(count));
        for (unsigned int j = 0; j < count; ++j) {
            unsigned short card;
            reader->Read(&card, sizeof(card));
            deck[i].push_back(static_cast<short>(card));
        }
        reader->Read(&player_index[i], 1);
        reader->Read(&control_mode[i], 1);
        reader->Read(&control_option[i], 1);
    }
    reader->Read(&difficulty, 1);
    reader->Read(&stage, 1);
    reader->Read(&music, 1);
    reader->Read(&seed, sizeof(seed));
    reader->Read(&count, sizeof(count));
    inputs.clear();
    if (count > 0x40000000) {
        return false;
    }
    for (unsigned int i = 0; i < count; ++i) {
        unsigned short value;
        reader->Read(&value, sizeof(value));
        inputs.push_back(value);
    }
    return true;
}
