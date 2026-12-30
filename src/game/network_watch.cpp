#include "game/network_display.h"

int g_WatchPolls;

void CNetworkBase::PollWatch() {
    if (++g_WatchPolls % 4 == 0) {
        CDPP_REQ_REPLAY packet;
        packet.replay_id = replay_id;
        packet.offset = replay_offset;
        Queue(packet, 32, false);
    }
}
