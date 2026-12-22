#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "town/minigame.h"
#include "town/minigame/brief_random_particle_body.h"

/* Advance the position and flag the record and global state when its timer expires. */
void advance_particle_until_timeout(BriefRandomParticleBody *record_data, ObjectPosition *motion,
                                    struct SpriteFrameState *unused_sprite) {
    u16 ticks_left;

    motion->x.v = (s32) (motion->x.v + motion->velocity_x.v);
    motion->y.v = (s32) (motion->y.v + motion->velocity_y.v);
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    record_data->ticks_left--;
    if ((s16)record_data->ticks_left <= 0) {
        NODE_HEADER(record_data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
