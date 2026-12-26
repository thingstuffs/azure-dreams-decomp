#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Advance the three motion components and set completion flags when the countdown expires. */
void old_tako_advance_particle_until_timeout(ScatteredSeedEffectBody *effect, ObjectPosition *motion) {
    u16 ticks_left;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    ticks_left = --effect->ticks;
    if ((ticks_left << 0x10) <= 0) {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
    }
}
