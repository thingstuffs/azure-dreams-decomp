#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame/effect.h"

/* Moves the particle by its velocity, animates it and marks it for removal when the animation ends. */
void move_particle_until_animation_ends(void *object_data, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 delta_y;
    s32 delta_z;

    delta_y = motion->velocity_y.v;
    delta_z = motion->velocity_z.v;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += delta_y;
    motion->z.v += delta_z;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(object_data);
    }
}
