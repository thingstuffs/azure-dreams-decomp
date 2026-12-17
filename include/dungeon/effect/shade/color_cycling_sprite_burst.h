#ifndef DUNGEON_EFFECT_SHADE_COLOR_CYCLING_SPRITE_BURST_H
#define DUNGEON_EFFECT_SHADE_COLOR_CYCLING_SPRITE_BURST_H

#include "common.h"

struct ColorCyclingBurstEffect;
struct ObjectPosition;
struct SpriteFrameState;

s32 create_dimmed_copy_effect(struct ColorCyclingBurstEffect *source, struct ObjectPosition *source_data,
    struct SpriteFrameState *visual_template);

#endif
