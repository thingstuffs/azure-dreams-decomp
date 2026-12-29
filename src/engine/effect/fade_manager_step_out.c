#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"

#include "engine/node.h"
#include "shared/sprite_frame_state.h"
#include "engine/effect.h"


/* Darken and narrow the sprite, then unlink and mark the node for removal when horizontal scale reaches zero or
 * less. */
void fade_manager_step_out(FadeManagerBody *manager, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 intensity = sprite->color.c.b;
    s32 scale_x = sprite->scale_x;
    u16 *flags;

    intensity -= 0x10;
    scale_x -= 0x200;
    sprite->scale_x = scale_x;
    if (intensity < 0) {
        intensity = 0;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    if (((s16)(sprite->scale_x)) > 0) {
        return;
    }

    unlink_node_if_registered(manager);
    /* Removal mark through a flags pointer: as a member store, the object_removal_flags load moves above it. */
    flags = &NODE_HEADER(manager)->flags;
    *flags |= NODE_REMOVE;
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
