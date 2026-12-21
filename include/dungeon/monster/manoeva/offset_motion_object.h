#ifndef DUNGEON_MONSTER_MANOEVA_OFFSET_MOTION_OBJECT_H
#define DUNGEON_MONSTER_MANOEVA_OFFSET_MOTION_OBJECT_H

#include "common.h"

/* Body allocated by spawn_offset_motion_object and advanced by its update callback. */
typedef struct OffsetMotionObjectBody {
    /* PAD: Bytes 0x04-0x1F, 0x22-0x23 keep the body layout. No use after node clearing in source or traces. */
    s16 *facing_source;
    u8 pad_04[0x1C];
    u16 remaining_ticks;
} OffsetMotionObjectBody;

struct ObjectPosition;
struct SpriteFrameState;
void update_offset_motion_object(OffsetMotionObjectBody *object, struct ObjectPosition *motion,
                                 struct SpriteFrameState *sprite);

#endif
