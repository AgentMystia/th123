#include "pattern/compiler.h"

namespace pattern {

void Compiler::BuildStartMap(State* state, unsigned char* map, unsigned* nullable, unsigned char mask) {
    int distance = 1;
    bool icase = ignore_case;
    for (; state; ++distance) {
        switch (state->type) {
        case kLiteral:
            if (map) {
                *map |= 4;
                char initial = static_cast<Literal*>(state)->Text()[0];
                for (unsigned i = 0; i < 256; ++i) {
                    if (traits->Translate(static_cast<char>(i), icase) == initial) {
                        map[i] |= mask;
                    }
                }
            }
            return;
        case kBackReference:
        case kRecurse:
            if (nullable) {
                *nullable |= mask;
            }
            // Fall through.
        case kDot:
            FillMap(map, mask);
            return;
        case kCase:
            icase = static_cast<Case*>(state)->ignore_case;
            // Fall through.
        default:
            state = state->successor;
            continue;
        case kJump:
            state = static_cast<Jump*>(state)->destination;
            // The target sees distance zero, even for a required repeat.
            distance = -1;
            continue;
        case kClose:
            if (static_cast<BackReference*>(state)->index >= 0) {
                state = state->successor;
                continue;
            }
            FillMap(map, mask);
            if (nullable) {
                *nullable |= mask;
            }
            return;
        case kStart:
            if (static_cast<BackReference*>(state)->index == -3) {
                state = state->successor->successor;
            } else {
                state = state->successor;
            }
            continue;
        case kLineEnd:
            if (map) {
                *map |= 4;
                map['\n'] |= mask;
                map['\r'] |= mask;
                map['\f'] |= mask;
                map[0x85] |= mask;
            }
            if (nullable) {
                BuildStartMap(state->successor, NULL, nullable, mask);
            }
            return;
        case kWordStart:
            BuildStartMap(state->successor, map, nullable, mask);
            if (map) {
                *map |= 4;
                for (unsigned i = 0; i < 256; ++i) {
                    if (!traits->IsClass(static_cast<char>(i), word_mask)) {
                        map[i] &= ~mask;
                    }
                }
            }
            return;
        case kWordEnd:
            BuildStartMap(state->successor, map, nullable, mask);
            if (map) {
                *map |= 4;
                for (unsigned i = 0; i < 256; ++i) {
                    if (traits->IsClass(static_cast<char>(i), word_mask)) {
                        map[i] &= ~mask;
                    }
                }
            }
            return;
        case kBufferEnd:
            if (nullable) {
                *nullable |= mask;
            }
            return;
        case kLongSet:
            if (map) {
                LongSet* set = static_cast<LongSet*>(state);
                if (set->single_character) {
                    *map |= 4;
                    for (unsigned i = 0; i < 256; ++i) {
                        const char ch = static_cast<char>(i);
                        if (&ch != TestLongSet(&ch, &ch + 1, set, program, ignore_case)) {
                            map[i] |= mask;
                        }
                    }
                } else {
                    FillMap(map, mask);
                }
            }
            return;
        case kSet:
            if (map) {
                *map |= 4;
                for (unsigned i = 0; i < 256; ++i) {
                    unsigned char ch = traits->Translate(static_cast<char>(i), icase);
                    if (static_cast<SmallSet*>(state)->members[ch]) {
                        map[i] |= mask;
                    }
                }
            }
            return;
        case kAlternate:
        case kLoop:
        case kRepeatDot:
        case kRepeatLiteral:
        case kRepeatSet:
        case kRepeatLongSet: {
            Alternate* split = static_cast<Alternate*>(state);
            // Bit 2 marks a completed map. Either branch can contribute.
            if (split->map[0] & 4) {
                if (map) {
                    *map |= 4;
                    for (unsigned i = 0; i <= 255; ++i) {
                        if (split->map[i] & 3) {
                            map[i] |= mask;
                        }
                    }
                }
                if (nullable && (split->nullable & 3)) {
                    *nullable |= mask;
                }
                return;
            }
            if (!Seen(state)) {
                Visit(state);
                BuildStartMap(state->successor, map, nullable, mask);
                if (state->type == kAlternate || !static_cast<Loop*>(state)->minimum || !distance) {
                    BuildStartMap(split->destination, map, nullable, mask);
                }
                return;
            } else {
                FillMap(map, mask);
                if (nullable) {
                    *nullable |= mask;
                }
                return;
            }
        }
        case kSoftEnd:
            if (map) {
                *map |= 4;
                map['\n'] |= mask;
                map['\r'] |= mask;
            }
            if (nullable) {
                *nullable |= mask;
            }
            return;
        case kAccept:
            FillMap(map, mask);
            if (nullable) {
                *nullable |= mask;
            }
            return;
        }
    }
}

}
