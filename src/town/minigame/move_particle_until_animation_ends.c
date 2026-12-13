#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

/* Advances the position and propagates flags from the processed result. */
void move_particle_until_animation_ends(void *object_data, ObjectPosition *motion, SpriteFrameState *result)
{
    s32 delta_y;
    s32 delta_z;

    delta_y = motion->velocity_y.v;
    delta_z = motion->velocity_z.v;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += delta_y;
    motion->z.v += delta_z;
    advance_sprite_animation_and_textures(result);
    if (result->flags & 0x6000) {
        NODE_HEADER(object_data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
