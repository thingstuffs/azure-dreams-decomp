#ifndef DUNGEON_ACTOR_ALTERNATING_SHADE_H
#define DUNGEON_ACTOR_ALTERNATING_SHADE_H

#include "common.h"

/* Created by create_alternating_shade_sprite and advanced through its installed shade callback. */
typedef struct AlternatingShadeBody {
    /* PAD: Bytes 0x00-0x65 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x66];
    u16 ticks_left;
    u16 frame;
    u16 intensity;
} AlternatingShadeBody;

struct ObjectPosition;
struct SpriteFrameState;
void alternate_effect_shade_and_decay(AlternatingShadeBody *effect, struct ObjectPosition *unused_position,
                                      struct SpriteFrameState *sprite);
struct ObjectNodeHeader *create_alternating_shade_sprite(s16 x, s16 y, s16 z, s32 size);

#endif
