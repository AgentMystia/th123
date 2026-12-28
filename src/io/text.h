#pragma once

// This game treats 0x81-0x9f and 0xe0-0xfe as Shift JIS lead bytes.
static __forceinline bool IsSjisLeadByte(unsigned char value) {
    if (value < 0x81) {
        return false;
    }
    if (value < 0xa0) {
        return true;
    }
    if (value < 0xe0) {
        return false;
    }
    if (value < 0xff) {
        return true;
    }
    return false;
}
