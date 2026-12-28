#pragma once

#include "layout.h"
#include <windows.h>
#include <imm.h>

// Position the IME candidate window relative to the game window.
void InitializeIme();
void AcceptImeInput();
void __stdcall InsertImeByte(char value);
void DeleteImeCharacter();
void UpdateImeComposition();
void CommitImeComposition();

// Lengths and caret positions in the game's Japanese text fields count bytes.
struct ImeState {
    enum { kCapacity = 1024, kCompositionCapacity = 256 };

    ImeState();
    ~ImeState() {}
    void SetActive(bool enable);
    void SetText(const char* value);
    const char* ReadText();
    const char* ReadComposition();
    bool TakeEnter();

    HIMC context;
    unsigned int unknown_04;
    char text[kCapacity];
    unsigned char unknown_408[kCapacity];
    char composition[kCompositionCapacity];
    signed char attributes[kCompositionCapacity];
    int limit;
    bool entered;
    bool text_changed;
    bool composition_changed;
    bool active;
    int caret;
};

TH123_SIZE(ImeState, 0xa14);
TH123_OFFSET(ImeState, text, 0x08);
TH123_OFFSET(ImeState, composition, 0x808);
TH123_OFFSET(ImeState, attributes, 0x908);
TH123_OFFSET(ImeState, limit, 0xa08);
TH123_OFFSET(ImeState, active, 0xa0f);
TH123_OFFSET(ImeState, caret, 0xa10);

extern ImeState g_Ime;
