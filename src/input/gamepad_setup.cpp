#include "input/direct_input.h"

static const int kAxisLimit = 1000;

BOOL CALLBACK SetGamepadRange(const DIDEVICEOBJECTINSTANCEA* axis, void*) {
    // The eight-byte stack alignment also affects VC8's private calls between
    // vector helpers, including the state copy shared with gamepad setup.
    __declspec(align(8)) DIPROPRANGE range;
    range.diph.dwSize = sizeof(range);
    range.diph.dwHeaderSize = sizeof(range.diph);
    range.diph.dwObj = axis->dwType;
    range.diph.dwHow = DIPH_BYID;
    range.lMin = -kAxisLimit;
    range.lMax = kAxisLimit;
    return SUCCEEDED(g_DirectInput.pads.back()->SetProperty(DIPROP_RANGE, &range.diph));
}
