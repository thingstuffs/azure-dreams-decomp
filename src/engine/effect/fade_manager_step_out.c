#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"

#include "engine/node.h"
#include "shared/sprite_frame_state.h"
#include "engine/effect.h"

extern s32 D_800814A0;

/* Decreases intensity and marks the object finished when its countdown expires. */
void fade_manager_step_out(FadeManagerBody *manager, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 intensity = sprite->color.c.b;
    s32 countdown = sprite->scale_x;
    u16 *flags;

    intensity -= 0x10;
    countdown -= 0x200;
    sprite->scale_x = countdown;
    if (intensity < 0) {
        intensity = 0;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    if (((s16)(sprite->scale_x)) > 0) {
        return;
    }

    unlink_node_if_registered(manager);
    /* Removal mark through a flags pointer: as a member store, the D_800814A0 load moves above it. */
    flags = &NODE_HEADER(manager)->flags;
    *flags |= NODE_REMOVE;
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}
