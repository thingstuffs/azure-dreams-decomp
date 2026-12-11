#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "town/scene/motion.h"
#include "town/data.h"


   /* the 0x2 bytes before arg0 in advance_three_component_motion, addressed as arg0[-1] */

/* Advance the three motion components and set completion flags when the countdown expires. */
void advance_three_component_motion(ScatteredSeedEffectBody *effect, ObjectPosition *motion) {
    u16 ticks_left;

    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    ticks_left = effect->ticks - 1;
    effect->ticks = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        /* BYTES: the node header's removal flag (the halfword before the body) is written through a byte offset; written as NODE_HEADER(effect)->flags = (u16)(NODE_HEADER(effect)->flags | 0x8000) or as NODE_HEADER(effect)->flags |= 0x8000 the unit differs */
        (*(u16 *)((u8 *)effect + -2)) = (u16) (((ObjectStatusPrefix16 *)effect)[-1].flags | 0x8000);
        scene_object_flags |= 0x8000;
    }
}
