#pragma once

#include "background/background.h"

class BG02 : public BackgroundBase {
public:
    BG02();

    virtual ~BG02() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
};

TH123_SIZE(BG02, 0x68);

class BG04 : public BackgroundBase {
public:
    BG04();

    virtual ~BG04() {}
    virtual void Update();
    virtual void DrawFront();
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
};

TH123_SIZE(BG04, 0x68);

class BG12 : public BackgroundBase {
public:
    BG12();

    virtual ~BG12() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
};

TH123_SIZE(BG12, 0x68);

class BG16 : public BackgroundBase {
public:
    BG16();

    virtual ~BG16() {}
    virtual void Update();
    virtual void DrawFront();
    virtual void DrawMiddle();
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
};

TH123_SIZE(BG16, 0x68);

class BG33 : public BackgroundBase {
public:
    BG33();

    virtual ~BG33() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
};

TH123_SIZE(BG33, 0x68);

class BG34 : public BackgroundBase {
public:
    BG34();

    virtual ~BG34() {}
    virtual void Update();
    virtual void DrawFront();
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
    unsigned char unknown_68[4];
    float unknown_6c;
};

TH123_SIZE(BG34, 0x70);

struct CloudOffsets {
    float large_x;
    float small_x;
};

class BG36 : public BackgroundBase {
public:
    BG36();

    virtual ~BG36() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
    CloudOffsets clouds;
};

TH123_SIZE(BG36, 0x70);

class BG37 : public BackgroundBase {
public:
    BG37();

    virtual ~BG37() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
    CloudOffsets clouds;
};

TH123_SIZE(BG37, 0x70);

class BG38 : public BackgroundBase {
public:
    BG38();

    virtual ~BG38() {}
    virtual void Update();
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);

    int frame;
    CloudOffsets clouds;
};

TH123_SIZE(BG38, 0x70);
