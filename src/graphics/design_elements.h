#pragma once

#include "graphics/design.h"
#include "graphics/gage.h"
#include "graphics/number.h"

class CDesignSprite : public CDesignObjectBase {
public:
    CDesignSprite();
    virtual void SetColor(unsigned long color);
    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);
    virtual void Draw();
    virtual void Draw(float x, float y);
    virtual void SetScale(float, float, float scale);

    CSprite sprite;
};

class CDesignGage : public CDesignObjectBase {
public:
    CDesignGage();
    virtual void SetColor(unsigned long color);
    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);
    virtual void Draw();
    virtual void Draw(float x, float y);

    CGage gage;
};

class CDesignNumber : public CDesignObjectBase {
public:
    CDesignNumber();
    virtual void SetColor(unsigned long color);
    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);
    virtual void Draw();
    virtual void Draw(float x, float y);

    CNumber number;
};

TH123_SIZE(CDesignSprite, 0xac);
TH123_SIZE(CDesignGage, 0xbc);
TH123_SIZE(CDesignNumber, 0xe4);
TH123_OFFSET(CDesignSprite, sprite, 0x18);
TH123_OFFSET(CDesignGage, gage, 0x18);
TH123_OFFSET(CDesignNumber, number, 0x18);
