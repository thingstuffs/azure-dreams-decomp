#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/player/effect.h"



/* Fade and enlarge the effect, marking it finished when its intensity falls below zero. */
void fade_and_grow_effect(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 intensity;
    u16 size;

    intensity = sprite->color.c.b;
    intensity -= 0x10;
    if (intensity < 0) {
        NODE_MARK_REMOVE(object);
        return;
    }

    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    size = sprite->offset_x + 0x100;
    sprite->offset_x = size;
    sprite->scale_y = size;
    sprite->scale_x = size;
}
