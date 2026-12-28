#include "game/scenario_commands.h"

static __forceinline unsigned char HexDigit(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return 0;
}

static __forceinline unsigned char ColorChannel(const char* text) {
    return (HexDigit(text[0]) << 4) | HexDigit(text[1]);
}

void CComCharacter::Read(char* arguments) {
    char delimiter[] = ",";
    char* context;
    name = strtok_s(arguments, delimiter, &context);
    x = atoi(strtok_s(NULL, delimiter, &context));
    y = atoi(strtok_s(NULL, delimiter, &context));
    side = static_cast<signed char>(atoi(strtok_s(NULL, delimiter, &context)));
    const char* color = strtok_s(NULL, delimiter, &context);
    red = ColorChannel(color);
    green = ColorChannel(color + 2);
    blue = ColorChannel(color + 4);
}
