#pragma once

#include <deque>
#include "layout.h"

// Nonnegative IDs select DirectInput gamepads in enumeration order.
enum InputDevice {
    kNoDevice = -2,
    kKeyboardDevice = -1
};

const int kInputButtonCount = 8;
const int kStickDeadZone = 500;

enum InputMask {
    kInputUp = 1,
    kInputDown = 2,
    kInputLeft = 4,
    kInputRight = 8,
    kInputFirstButton = 16
};

// Keyboard bindings use scan codes. For pads, buttons are indices in DIJOYSTATE.
// A negative binding leaves the associated counter unchanged.
enum BindingIndex {
    kBindUp,
    kBindDown,
    kBindLeft,
    kBindRight,
    kFirstButtonBinding
};

struct InputBindings {
    signed char device;
    int keys[kFirstButtonBinding + kInputButtonCount];
};

// Signed axis counts are negative for left/up. A magnitude of one is the first frame.
struct InputCounters {
    int horizontal;
    int vertical;
    unsigned buttons[kInputButtonCount];
};

class CInputManager {
public:
    CInputManager();
    virtual ~CInputManager();
    virtual void Update();

    void SetBindings(const InputBindings& config);
    void Clear();

    InputBindings bindings;
    InputCounters held;
};

class CInputManagerEx : public CInputManager {
public:
    CInputManagerEx() {
        playback = false;
        input = 0;
    }

    virtual void Update();

    // During playback, input supplies the raw frame and output echoes it unchanged.
    // Live input uses the low twelve bits of output. Read it only after Update().
    unsigned short input;
    unsigned short output;
    bool playback;
};

// The character borrows this pair from a profile. A nonzero option disables
// synthesis of additional actions from near-simultaneous button presses.
struct BattleController {
    CInputManagerEx* manager;
    unsigned char control_option;
};

TH123_SIZE(BattleController, 0x08);
TH123_OFFSET(BattleController, control_option, 0x04);

class CInputManagerCluster : public CInputManager {
public:
    virtual void Update();
    signed char ActiveDevice() const;

    // Sources are borrowed and updated separately before merging.
    std::deque<CInputManager*> sources;
    signed char active_device;

private:
    __forceinline const CInputManager& Source(size_t index) const {
        return *sources.begin()[index];
    }
};

TH123_SIZE(InputBindings, 0x34);
TH123_OFFSET(InputBindings, keys, 0x04);
TH123_SIZE(InputCounters, 0x28);
TH123_OFFSET(InputCounters, buttons, 0x08);
TH123_SIZE(CInputManager, 0x60);
TH123_OFFSET(CInputManager, bindings, 0x04);
TH123_OFFSET(CInputManager, held, 0x38);
TH123_SIZE(CInputManagerEx, 0x68);
TH123_OFFSET(CInputManagerEx, input, 0x60);
TH123_OFFSET(CInputManagerEx, output, 0x62);
TH123_OFFSET(CInputManagerEx, playback, 0x64);
TH123_SIZE(CInputManagerCluster, 0x78);
TH123_OFFSET(CInputManagerCluster, sources, 0x60);
TH123_OFFSET(CInputManagerCluster, active_device, 0x74);
