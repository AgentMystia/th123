#include <winsock2.h>
#include "network/session.h"

// The connection menu selects a primary and an alternate game version.
extern const SessionVersion kSessionVersions[] = {
    {{0xd965736e, 0x486ec4ff, 0x92a17c8d, 0x95723431}},
    {{0xc867c946, 0x4d44f2ac, 0xeeecb1b8, 0x4a40d5d4}}
};

SessionVersion LinkedVersion() {
    return kSessionVersions[0];
}

SessionVersion StandaloneVersion() {
    return kSessionVersions[1];
}
