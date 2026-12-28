#pragma once

#include <deque>
#include <list>
#include <map>
#include <set>
#include <string>
#include "graphics/renderer.h"
#include "graphics/sprite.h"
#include "script/script.h"

struct OpeningLayer {
    OpeningLayer();
    ~OpeningLayer();
    void Draw();

    std::deque<TextureHandle> textures;
    std::deque<CSpriteEx> sprites;
    float x, y;
    float u, v;
    float scale_x, scale_y;
    float angle;
    float start_x, start_y;
    float start_u, start_v;
    unsigned char alpha, start_alpha;
    unsigned char red, start_red;
    unsigned char green, start_green;
    unsigned char blue, start_blue;
    float start_scale_x, start_scale_y;
    float start_angle;
    BlendMode blend;
    DWORD address_u, address_v;
    unsigned int frame, interval;
};

struct OpeningCue {
    int layer;
    unsigned int start, end;
    union {
        float value;
        int color;
    };
    int easing;
    int command;

    bool operator<(const OpeningCue& other) const { return start < other.start; }
};

class OpeningScript {
public:
    enum Command {
        kTempo, kPicture, kRectangle, kTrack, kPlay, kX, kY, kU, kV, kRed, kGreen, kBlue,
        kAlpha, kScaleX, kScaleY, kAngle, kInterval, kNotify, kEnd
    };
    // The list preserves draw order and stable addresses for lookup by script ID.
    typedef std::list<OpeningLayer> Layers;
    typedef std::map<int, OpeningLayer*> Index;
    typedef std::multiset<OpeningCue> Cues;

    OpeningScript();
    ~OpeningScript();
    void Initialize();
    bool Load(const char* path);
    void Clear();
    bool Update();
    void Draw();

    int tempo;
    DWORD started;
    unsigned int elapsed, duration;
    unsigned int beat, origin;  // Beat and millisecond offset of the last tempo change.
    CScript script;
    Index layers_by_id;
    Layers layers;
    Cues cues;
    std::string track;
    int notification;

private:
    float Ease(int curve, float t) const;
    void Apply(float& current, float& initial, const OpeningCue& cue, unsigned int time) const;
    void Apply(unsigned char& current, unsigned char& initial,
               const OpeningCue& cue, unsigned int time) const;
};

TH123_SIZE(OpeningLayer, 0x7c);
TH123_OFFSET(OpeningLayer, x, 0x28);
TH123_OFFSET(OpeningLayer, alpha, 0x54);
TH123_OFFSET(OpeningLayer, blend, 0x68);
TH123_OFFSET(OpeningLayer, frame, 0x74);
TH123_SIZE(OpeningCue, 0x18);
TH123_OFFSET(OpeningCue, command, 0x14);
TH123_SIZE(OpeningScript, 0x90);
TH123_OFFSET(OpeningScript, script, 0x18);
TH123_OFFSET(OpeningScript, layers_by_id, 0x4c);
TH123_OFFSET(OpeningScript, layers, 0x58);
TH123_OFFSET(OpeningScript, cues, 0x64);
TH123_OFFSET(OpeningScript, track, 0x70);
TH123_OFFSET(OpeningScript, notification, 0x8c);
