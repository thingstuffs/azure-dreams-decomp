#ifndef DUNGEON_ACTOR_POSITIONED_GRAPHIC_EFFECT_H
#define DUNGEON_ACTOR_POSITIONED_GRAPHIC_EFFECT_H

#include "common.h"

/* Body allocated by create_positioned_graphic_object and faded by its update callback. */
typedef struct PositionedGraphicEffectBody {
    /* PAD: Bytes 0x00-0x03, 0x08-0x63 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x4];
    struct ActorRecord *target;
    u8 pad_08[0x5C];
    s16 phase;
    s16 frames_left;
} PositionedGraphicEffectBody;

#endif
