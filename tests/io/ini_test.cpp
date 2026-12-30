#include "io/ini.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    IniFile ini;
    assert(ini.path[0] == '\0' && g_Ini.path[0] == '\0');
    assert(!ini.Open("missing.ini"));
    assert(CreateDirectoryA("folder.ini", 0));
    assert(!ini.Open("folder.ini"));

    FILE* file = fopen("configex123.ini", "wb");
    assert(file);
    assert(fputs("[Replay]\r\nfile_vs=%h%min_%p1\r\nnumber=42\r\n", file) >= 0);
    assert(fclose(file) == 0);

    assert(ini.Open("configex123.ini"));
    assert(ini.ReadInt("replay", "number") == 42);
    assert(ini.ReadInt("replay", "absent") == -1);
    char value[32];
    assert(ini.ReadString("replay", "file_vs", value, sizeof(value)) == 10);
    assert(strcmp(value, "%h%min_%p1") == 0);
    assert(ini.ReadString("replay", "file_vs", value, 3) == 2);
    assert(strcmp(value, "%h") == 0);
    assert(ini.ReadString("replay", "absent", value, sizeof(value)) == 0);
    assert(value[0] == 0);
    return 0;
}
