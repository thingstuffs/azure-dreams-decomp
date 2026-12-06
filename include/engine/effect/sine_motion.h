#ifndef ENGINE_EFFECT_SINE_MOTION_H
#define ENGINE_EFFECT_SINE_MOTION_H
#include "common.h"
#include "shared/object_node.h"
#include "slus/jtbl_800517CC.h"
struct Controller;
typedef struct SineMotionEffectNode {
    ObjectNodeHeader header;
    EffectState800517CC body;
} SineMotionEffectNode;
#endif
