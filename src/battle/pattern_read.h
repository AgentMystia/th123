#pragma once

#include "battle/animation.h"
#include "io/resource_reader.h"

namespace PatternRead {

__forceinline void Read(ResourceReader& input, void* destination, unsigned int size) {
    input.reader->Read(destination, size);
}

__forceinline void ReadStyle(ResourceReader& input, FrameData& frame,
                             const char& version, short& value) {
    frame.style = new FrameStyle;
    short blend;
    Read(input, &blend, 2);
    switch (blend) {
    case 0:
        frame.style->blend = kBlendAlpha;
        break;
    case 1:
        frame.style->blend = kBlendAdd;
        break;
    case 2:
        frame.style->blend = kBlendSubtract;
        break;
    }
    // PAT stores the four channels in alpha, red, green, blue order.
    Read(input, reinterpret_cast<unsigned char*>(&frame.style->color) + 3, 1);
    Read(input, reinterpret_cast<unsigned char*>(&frame.style->color) + 2, 1);
    Read(input, reinterpret_cast<unsigned char*>(&frame.style->color) + 1, 1);
    Read(input, &frame.style->color, 1);

    if (version >= 5) {
        Read(input, &value, 2);
        frame.style->scale.x = value / 100.0f;
        Read(input, &value, 2);
        frame.style->scale.y = value / 100.0f;
    } else {
        Read(input, &value, 2);
        frame.style->scale.y = frame.style->scale.x = value / 100.0f;
    }
    Read(input, &value, 2);
    frame.style->rotation.x = static_cast<float>(value);
    Read(input, &value, 2);
    frame.style->rotation.y = static_cast<float>(value);
    Read(input, &value, 2);
    frame.style->rotation.z = static_cast<float>(value);
}

__forceinline void ReadImage(ResourceReader& input, FrameData& frame,
                             int base_texture, const char& version, short& value) {
    int texture;
    Read(input, &texture, 4);
    frame.texture = static_cast<short>(base_texture + static_cast<short>(texture));
    Read(input, &frame.x, 2);
    Read(input, &frame.y, 2);
    Read(input, &frame.width, 2);
    Read(input, &frame.height, 2);
    Read(input, &frame.origin_x, 2);
    Read(input, &frame.origin_y, 2);
    Read(input, &frame.duration, 2);
    Read(input, &frame.type, 1);
    if (frame.type == FrameData::kStyled) {
        ReadStyle(input, frame, version, value);
    }
}

} // namespace PatternRead
