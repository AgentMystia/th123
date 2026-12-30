#include "input/menu_connect.h"
#include "input/controls.h"
#include "input/menu_assets.h"
#include "io/file.h"

bool CMenuConnect::BeginFavorites() {
    g_TextureManager.Release(list_texture);
    list_texture = 0;
    entries.clear();
    CFileReader file("address.txt");
    if (!file.IsOpen()) {
        return false;
    }
    if (!file.GetSize()) {
        return false;
    }
    char* buffer = new char[file.GetSize() + 1];
    buffer[file.GetSize()] = 0;
    file.Read(buffer, file.GetSize());
    char separators[] = "\r\n";
    char* next;
    std::string text;
    char* entry = strtok_s(buffer, separators, &next);
    if (!entry) {
        // Retail also returns without freeing buffer for a file of only line breaks.
        return false;
    }
    text += entry;
    text += "<br>";
    entries.push_back(entry);
    int count = 1;
    while (entry && count < 16) {
        entry = strtok_s(NULL, separators, &next);
        if (entry) {
            text += entry;
            text += "<br>";
            entries.push_back(entry);
            ++count;
        }
    }
    delete[] buffer;
    list_texture = g_TextureManager.CreateText(text.c_str(), &g_DialogFont, 256, 256, NULL, NULL);
    list.SetTexture(list_texture, 0, 0, 256, 16);
    list_cursor.BindVertical(MenuInput(), entries.size(), 1);
    return true;
}
