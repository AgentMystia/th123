#include "game/network_display.h"

int g_WatchPolls;

void CNetworkBase::PollWatch() {
    if (++g_WatchPolls % 4 == 0) {
        CDPP_REQ_REPLAY packet;
        packet.complete = unknown_6c0;
        packet.offset = unknown_6c4;
        Queue(packet, 32, false);
    }
}
