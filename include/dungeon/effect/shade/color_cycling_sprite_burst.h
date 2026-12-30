#ifndef DUNGEON_EFFECT_SHADE_COLOR_CYCLING_SPRITE_BURST_H
#define DUNGEON_EFFECT_SHADE_COLOR_CYCLING_SPRITE_BURST_H

#include "common.h"

struct ColorCyclingBurstEffect;
struct ObjectPosition;
struct SpriteFrameState;

struct ObjectNodeHeader *create_dimmed_copy_effect(struct ColorCyclingBurstEffect *source,
                                                   struct ObjectPosition *origin,
                                                   struct SpriteFrameState *visual_template);

#endif
