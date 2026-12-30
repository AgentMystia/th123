#include "input/menu_connect.h"
#include "io/game_config.h"

void CMenuConnect::RememberAddress() {
    char buffer[MAX_PATH];
    wsprintfA(buffer, "%s:%d", endpoint.c_str(), port);
    std::string saved(buffer);
    for (std::deque<std::string>::iterator i = config->history.begin();
         i != config->history.end(); ++i) {
        if (*i == saved) {
            config->history.erase(i);
            break;
        }
    }
    config->history.push_front(buffer);
    if (config->history.size() > 5) {
        config->history.pop_back();
    }
}
