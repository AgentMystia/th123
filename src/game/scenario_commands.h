#pragma once

#include "script/script_commands.h"

// Character lines include six hexadecimal digits after the side field.
class CComCharacter : public CCommandBase {
public:
    virtual void Read(char* arguments);

    std::string name;
    int x;
    int y;
    signed char side;
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

TH123_SIZE(CComCharacter, 0x30);
TH123_OFFSET(CComCharacter, side, 0x2c);

namespace ScenarioCommands {

// These are the command IDs used by the interpreter. Both Bgm spellings
// register the same command and an unknown keyword is treated as speech.
enum CommandId {
    kLabel = 0, kText = 1, kCharacter = 2, kFace = 3, kBalloon = 4,
    kAction = 5, kObject = 6, kStage = 7, kBackground = 8, kCG = 9,
    kPlayBgm = 10, kStopBgm = 12, kFadeBgm = 14, kPlaySE = 15,
    kCrossFadeBgm = 16, kSleep = 17, kNext = 18, kFont = 19,
    kTextColor = 20, kWindowColor = 21, kWindowPos = 22, kHide = 23,
    kResult = 24, kStaffRoll = 25, kEnd = 26
};

typedef TCommand1<std::string> Text;
typedef TCommand1<int> Number;
typedef TCommand2<int, int> Pair;
typedef TCommand2<std::string, std::string> Face;
typedef TCommand2<std::string, int> NamedAction;
typedef TCommand3<std::string, int, bool> CrossFade;
typedef TCommand4<std::string, int, float, float> PositionedObject;
typedef TCommand4<std::string, int, int, int> NamedValues;
typedef TCommand4<unsigned char, unsigned char, unsigned char, unsigned char> WindowColor;

} // namespace ScenarioCommands
