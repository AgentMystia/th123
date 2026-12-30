#include "input/menu_connect.h"
#include "input/profile.h"
#include "io/game_config.h"
#include "io/ini.h"
#include "game/mode.h"
#include "game/network_display.h"

void CMenuConnect::StartHost() {
    CloseNetwork();
    network = CreateHost();
    network->SetName(Profile(0)->display_name.c_str(), allow_spectators);
    network->session.Open(LinkedVersion(), static_cast<unsigned short>(port));
    if (IsStandalone()) {
        network->session.alternate = StandaloneVersion();
    }
    network->session.unknown_11c = 1;
}

void CMenuConnect::StartClient() {
    CloseNetwork();
    network = CreateClient();
    unsigned short local_port = 0;
    if (g_Ini.Open("configex123.ini")) {
        local_port = static_cast<unsigned short>(g_Ini.ReadInt("network", "clientport"));
    }
    if (IsStandalone()) {
        network->session.Open(StandaloneVersion(), local_port);
        network->session.alternate = LinkedVersion();
    } else {
        network->session.Open(LinkedVersion(), local_port);
        network->session.alternate = StandaloneVersion();
    }
    network->session.unknown_11c = 1;
    SessionRequest request;
    if (playing) {
        request.playing = true;
        strcpy_s(request.name, sizeof request.name, Profile(0)->display_name.c_str());
        request.name_length = static_cast<unsigned char>(strlen(request.name));
    } else {
        request.playing = false;
        request.name_length = 0;
    }
    network->session.Request(endpoint.c_str(), static_cast<unsigned short>(port),
                             request, sizeof request);
}
