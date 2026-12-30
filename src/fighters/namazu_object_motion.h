#pragma once

#include "fighters/namazu.h"
#include "fighters/butterfly_object_motion.h"

namespace namazu_objects {

using namespace butterfly_objects;
typedef NamazuObject Object;

__forceinline void DecayRing(float* args, float damping) {
    args[1] *= damping;
}

__forceinline void Widen(Object& o) {
    o.scale.x += o.parameters[1];
    DecayRing(o.parameters, 0.97f);
}

} // namespace namazu_objects
