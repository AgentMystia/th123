#pragma once

#include "script/script_commands.h"

// Registration and dispatch must agree on the concrete argument types.
namespace OpeningCommands {

typedef TCommand2<int, int> Pair;
typedef TCommand1<std::string> Track;
typedef TCommand1<int> Number;
typedef TCommand5<int, std::string, int, int, int> Picture;
typedef TCommand6<int, int, int, int, int, int> RectCommand;
typedef TCommand5<int, float, float, float, int> Motion;
typedef TCommand5<int, float, float, int, int> Color;

}
