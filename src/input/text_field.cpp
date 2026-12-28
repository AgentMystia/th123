#include "input/text_field.h"
#include "input/ime.h"
#include "input/font.h"

TextField::TextField() {}
TextField::~TextField() {}

void TextField::Bind(CFont* source, int max_bytes) {
    font = source;
    limit = max_bytes;
    g_Ime.limit = max_bytes;
    if (g_Ime.limit >= ImeState::kCapacity - 1) {
        g_Ime.limit = ImeState::kCapacity - 1;
    }
    const FontStyle& style = font->style;
    height = style.height;
    margin_x = style.margin_x + style.outline;
    margin_y = style.margin_y + style.outline;
    frames = 0;
}

void TextField::Release() {
    g_TextureManager.Release(text_texture);
    g_TextureManager.Release(composition_texture);
}

void TextField::Read(std::string& value) {
    value = g_Ime.ReadText();
}

signed char TextField::Update() {
    if (g_Ime.active) {
        ++frames;
        if (g_Ime.TakeEnter()) {
            if (composition_texture) {
                g_TextureManager.Release(composition_texture);
                composition_texture = 0;
            }
            if (text_texture) {
                g_TextureManager.Release(text_texture);
                text_texture = 0;
            }
            frames = 0;
            g_Ime.SetActive(false);
            return kAccepted;
        }

        const char* value = g_Ime.ReadText();
        if (value) {
            g_TextureManager.Release(text_texture);
            text_texture = g_TextureManager.CreateText(value, font, 512, 32, NULL, NULL);
            text.SetTexture(text_texture, margin_x, margin_y, height / 2, height);
        }
        value = g_Ime.ReadComposition();
        if (value) {
            g_TextureManager.Release(composition_texture);
            composition_texture = g_TextureManager.CreateText(value, font, 512, 32, NULL, NULL);
            composition.SetTexture(composition_texture, margin_x, margin_y, height / 2, height);
        }
        return kEditing;
    }
    return kInactive;
}
