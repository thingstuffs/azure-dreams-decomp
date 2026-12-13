#include "common.h"
#include "shared/entity.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Advance the three motion components and set completion flags when the countdown expires. */
void advance_three_component_motion(ScatteredSeedEffectBody *effect, ObjectPosition *motion) {
    u16 ticks_left;

    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    ticks_left = effect->ticks - 1;
    effect->ticks = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
    }
}
