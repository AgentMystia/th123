#include "input/opening_script.h"
#include "core/sound.h"
#include "sound/track.h"
#include <mmsystem.h>

bool OpeningScript::Update() {
    notification = 0;
    if (!started) {
        elapsed = 0;
        CueStageTrack(track.c_str());
        started = timeGetTime();
    } else {
        unsigned int now = timeGetTime() - started;
        // Average the clock with the next expected 16 ms frame.
        elapsed = (now + elapsed + 16) / 2;
        if (elapsed >= duration) {
            return false;
        }
    }

    for (Cues::iterator cue = cues.begin(); cue != cues.end() && elapsed >= cue->start;) {
        if (cue->command == kPlay) {
            PlayStageTrack(NULL);
        } else if (cue->command == kNotify) {
            notification = 1;
        } else {
            OpeningLayer& layer = *layers_by_id.find(cue->layer)->second;
            switch (cue->command) {
            case kX:
                Apply(layer.x, layer.start_x, *cue, elapsed);
                break;
            case kY:
                Apply(layer.y, layer.start_y, *cue, elapsed);
                break;
            case kRed:
                Apply(layer.red, layer.start_red, *cue, elapsed);
                break;
            case kGreen:
                Apply(layer.green, layer.start_green, *cue, elapsed);
                break;
            case kBlue:
                Apply(layer.blue, layer.start_blue, *cue, elapsed);
                break;
            case kU:
                Apply(layer.u, layer.start_u, *cue, elapsed);
                break;
            case kV:
                Apply(layer.v, layer.start_v, *cue, elapsed);
                break;
            case kAlpha:
                Apply(layer.alpha, layer.start_alpha, *cue, elapsed);
                break;
            case kScaleX:
                Apply(layer.scale_x, layer.start_scale_x, *cue, elapsed);
                break;
            case kScaleY:
                Apply(layer.scale_y, layer.start_scale_y, *cue, elapsed);
                break;
            case kAngle:
                Apply(layer.angle, layer.start_angle, *cue, elapsed);
                break;
            }
        }
        if (elapsed >= cue->end) {
            cue = cues.erase(cue);
        } else {
            ++cue;
        }
    }
    for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
        it->frame = elapsed / it->interval;
    }
    return true;
}
