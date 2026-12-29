#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "slus.h"
#include "dungeon/item_callbacks_api.h"



/* Remove the burst particle when its animation ends or it goes off screen. Otherwise show and animate it, and in
 * radial mode move it, damp its motion and fade its colour. */
void update_radial_burst_particle(RadialParticleBurstBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u8 red;
    u8 blue;
    u8 green;

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        NODE_MARK_REMOVE(body);
        return;
    }
    body->tick_count++;
    if (body->tick_count > 0) {
        sprite->flags &= ~SPRITE_HIDDEN;
        advance_sprite_animation_and_textures(sprite);
    }
    if (body->radial_mode != 0) {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_x.v =
            (motion->velocity_x.v - (motion->velocity_x.v >> 2));
        motion->velocity_y.v =
            (motion->velocity_y.v - (motion->velocity_y.v >> 2));
        motion->velocity_z.v =
            (motion->velocity_z.v - (motion->velocity_z.v >> 2));
        red = sprite->color.c.r;
        green = sprite->color.c.g;
        sprite->color.c.r =
            (red - (red >> 1));
        blue = sprite->color.c.b;
        sprite->color.c.g =
            (green - (green >> 1));
        sprite->color.c.b =
            (blue - (blue >> 1));
    }
}
