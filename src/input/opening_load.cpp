#include "input/opening_script.h"
#include "input/opening_commands.h"

enum Pivot { kTopLeft, kCenter, kBottomLeft, kTopRight, kBottomRight };

// Bit 0 clamps U, bit 1 clamps V. An unrecognized mode leaves both unchanged.
static __forceinline void SetAddress(OpeningLayer& layer, int mode) {
    switch (mode) {
    case 0:
        layer.address_u = D3DTADDRESS_WRAP;
        layer.address_v = D3DTADDRESS_WRAP;
        break;
    case 1:
        layer.address_u = D3DTADDRESS_CLAMP;
        layer.address_v = D3DTADDRESS_WRAP;
        break;
    case 2:
        layer.address_u = D3DTADDRESS_WRAP;
        layer.address_v = D3DTADDRESS_CLAMP;
        break;
    case 3:
        layer.address_u = D3DTADDRESS_CLAMP;
        layer.address_v = D3DTADDRESS_CLAMP;
        break;
    }
}

bool OpeningScript::Load(const char* path) {
    using namespace OpeningCommands;

    if (!script.Load(path)) {
        return false;
    }

    tempo = 120;
    beat = 0;
    origin = 0;
    CCommandBase* command;
    while ((command = script.Next()) != NULL) {
        switch (command->id) {
        case kTempo: {
            Pair* args = static_cast<Pair*>(command);
            // Finish the previous segment before switching to the new beat length.
            origin += (args->arg1 - beat) * 60000 / tempo;
            beat = args->arg1;
            tempo = args->arg2;
            break;
        }
        case kTrack:
            track = static_cast<Track*>(command)->arg1;
            break;
        case kPicture: {
            Picture* args = static_cast<Picture*>(command);
            if (args->arg2.empty()) {
                break;
            }
            Index::iterator it = layers_by_id.find(args->arg1);
            OpeningLayer* layer;
            if (it == layers_by_id.end()) {
                layers.push_back(OpeningLayer());
                layer = &layers.back();
                layers_by_id.insert(std::make_pair(args->arg1, layer));
            } else {
                layer = it->second;
            }
            SetAddress(*layer, args->arg3);
            unsigned width, height;
            layer->textures.push_back(g_TextureManager.Load(args->arg2.c_str(), &width, &height));
            layer->sprites.push_back(CSpriteEx());
            switch (args->arg4) {
            case kTopLeft:
                layer->sprites.back().SetTexture(layer->textures.back(),
                                                 0, 0, width, height);
                break;
            case kCenter:
                layer->sprites.back().SetTexture(layer->textures.back(),
                                                 0, 0, width, height, width / 2, height / 2);
                break;
            case kBottomLeft:
                layer->sprites.back().SetTexture(layer->textures.back(),
                                                 0, 0, width, height, 0, height);
                break;
            case kTopRight:
                layer->sprites.back().SetTexture(layer->textures.back(),
                                                 0, 0, width, height, width, 0);
                break;
            case kBottomRight:
                layer->sprites.back().SetTexture(layer->textures.back(),
                                                 0, 0, width, height, width, height);
                break;
            }
            layer->blend = static_cast<BlendMode>(args->arg5);
            break;
        }
        case kRectangle: {
            RectCommand* args = static_cast<RectCommand*>(command);
            Index::iterator it = layers_by_id.find(args->arg1);
            OpeningLayer* layer;
            if (it == layers_by_id.end()) {
                layers.push_back(OpeningLayer());
                layer = &layers.back();
                layers_by_id.insert(std::make_pair(args->arg1, layer));
            } else {
                layer = it->second;
            }
            SetAddress(*layer, args->arg4);
            unsigned int width = args->arg2;
            unsigned int height = args->arg3;
            layer->sprites.push_back(CSpriteEx());
            switch (args->arg5) {
            case kTopLeft:
                layer->sprites.back().SetTexture(0, 0, 0, width, height);
                break;
            case kCenter:
                layer->sprites.back().SetTexture(0, 0, 0, width, height, width / 2, height / 2);
                break;
            case kBottomLeft:
                layer->sprites.back().SetTexture(0, 0, 0, width, height, 0, height);
                break;
            case kTopRight:
                layer->sprites.back().SetTexture(0, 0, 0, width, height, width, 0);
                break;
            case kBottomRight:
                layer->sprites.back().SetTexture(0, 0, 0, width, height, width, height);
                break;
            }
            layer->blend = static_cast<BlendMode>(args->arg6);
            break;
        }
        // Motion and color commands use fractional beats. Event beats are integers.
        case kX:
        case kY:
        case kU:
        case kV:
        case kScaleX:
        case kScaleY:
        case kAngle: {
            Motion* args = static_cast<Motion*>(command);
            if (layers_by_id.find(args->arg1) != layers_by_id.end()) {
                OpeningCue cue;
                cue.command = command->id;
                cue.layer = args->arg1;
                cue.start = static_cast<unsigned int>((args->arg2 - beat) * 60000.0 /
                            static_cast<float>(tempo) + static_cast<float>(origin));
                cue.end = static_cast<unsigned int>((args->arg2 + args->arg3 - beat) * 60000.0 /
                          static_cast<float>(tempo) + static_cast<float>(origin));
                cue.value = args->arg4;
                cue.easing = args->arg5;
                cues.insert(cue);
            }
            break;
        }
        case kRed:
        case kGreen:
        case kBlue:
        case kAlpha: {
            Color* args = static_cast<Color*>(command);
            if (layers_by_id.find(args->arg1) != layers_by_id.end()) {
                OpeningCue cue;
                cue.command = command->id;
                cue.layer = args->arg1;
                cue.start = static_cast<unsigned int>((args->arg2 - beat) * 60000.0 /
                            static_cast<float>(tempo) + static_cast<float>(origin));
                cue.end = static_cast<unsigned int>((args->arg2 + args->arg3 - beat) * 60000.0 /
                          static_cast<float>(tempo) + static_cast<float>(origin));
                cue.color = args->arg4;
                cue.easing = args->arg5;
                cues.insert(cue);
            }
            break;
        }
        case kInterval: {
            Pair* args = static_cast<Pair*>(command);
            Index::iterator it = layers_by_id.find(args->arg1);
            if (it != layers_by_id.end()) {
                it->second->interval = args->arg2;
            }
            break;
        }
        case kNotify: {
            Number* args = static_cast<Number*>(command);
            OpeningCue cue;
            cue.command = kNotify;
            cue.end = cue.start = (args->arg1 - beat) * 60000 / tempo + origin;
            cues.insert(cue);
            break;
        }
        case kPlay: {
            Number* args = static_cast<Number*>(command);
            OpeningCue cue;
            cue.command = kPlay;
            cue.end = cue.start = (args->arg1 - beat) * 60000 / tempo + origin;
            cues.insert(cue);
            break;
        }
        case kEnd:
            duration = (static_cast<Number*>(command)->arg1 - beat) * 60000 / tempo + origin;
            break;
        }
    }
    started = 0;
    notification = 0;
    return true;
}
