#include "graphics/design_elements.h"

CDesignSprite::CDesignSprite() {}

void CDesignSprite::SetScale(float, float, float scale) {
    sprite.SetScale(scale, scale);
}

void CDesignSprite::SetColor(unsigned long color) {
    sprite.SetColor(color);
}

void CDesignSprite::SetColors(const unsigned long* colors) {
    sprite.SetColors(colors);
}

void CDesignSprite::MultiplyColor(unsigned long color) {
    sprite.MultiplyColor(color);
}

void CDesignSprite::Draw() {
    if (visible) {
        sprite.Draw(position.x + offset.x, position.y + offset.y);
    }
}

void CDesignSprite::Draw(float x, float y) {
    if (visible) {
        sprite.Draw(position.x + offset.x + x, position.y + offset.y + y);
    }
}

CDesignGage::CDesignGage() {}

void CDesignGage::SetColor(unsigned long color) {
    gage.SetColor(color);
}

void CDesignGage::SetColors(const unsigned long* colors) {
    gage.SetColors(colors);
}

void CDesignGage::MultiplyColor(unsigned long color) {
    gage.MultiplyColor(color);
}

void CDesignGage::Draw() {
    if (visible) {
        gage.Draw(position.x + offset.x, position.y + offset.y);
    }
}

void CDesignGage::Draw(float x, float y) {
    if (visible) {
        gage.Draw(position.x + offset.x + x, position.y + offset.y + y);
    }
}

CDesignNumber::CDesignNumber() {}

void CDesignNumber::SetColor(unsigned long color) {
    number.SetColor(color);
}

void CDesignNumber::SetColors(const unsigned long* colors) {
    number.SetColors(colors);
}

void CDesignNumber::MultiplyColor(unsigned long color) {
    number.MultiplyColor(color);
}
