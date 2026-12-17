#ifndef DUNGEON_EFFECT_SCREEN_TIMED_TILE_EFFECT_H
#define DUNGEON_EFFECT_SCREEN_TIMED_TILE_EFFECT_H

#include "common.h"

struct ObjectPosition;
struct SpriteFrameState;

/* The countdown and cleanup view of the central effect body. */
typedef struct TimedTileEffectBody {
    u8 pad00[0x10];
    s16 tile_x;
    s16 tile_y;
    u8 pad14[6];
    u16 unk1A;
    s16 tile_flag_mode;
    u16 ticks_left;
    s16 slot_index;
} TimedTileEffectBody;

void update_timed_tile_effect(TimedTileEffectBody *object, struct ObjectPosition *unused,
    struct SpriteFrameState *related_object);

#endif
