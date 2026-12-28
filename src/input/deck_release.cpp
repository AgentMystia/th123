#include "input/deck_edit.h"

CProfileDeckEdit::~CProfileDeckEdit() {
    g_TextureManager.Release(description_texture);
    g_TextureManager.Release(digits_texture);
    g_TextureManager.Release(name_texture);
    g_TextureManager.Release(faces_texture);
    design.Clear();
    catalog.Clear();
    CardReader reader;
    reader.ReleaseSystemCards();
    reader.LoadSystemCards(255, 96, 96);
}
