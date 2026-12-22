#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/item.h"
#include "slus.h"
#include "dungeon/item_callbacks_api.h"



/* Flag blocked records or advance their state, damping motion and fading color when enabled. */
void advance_or_block_fading_record(RadialParticleBurstBody *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u8 red;
    u8 blue;
    u8 green;

    if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    body->tick_count++;
    if ((s16)body->tick_count > 0) {
        sprite->flags &= ~SPRITE_HIDDEN;
        advance_sprite_animation_and_textures(sprite);
    }
    if (body->radial_mode != 0) {
        motion->x.v =
            (s32)(motion->x.v + motion->velocity_x.v);
        motion->y.v =
            (s32)(motion->y.v + motion->velocity_y.v);
        motion->z.v =
            (s32)(motion->z.v + motion->velocity_z.v);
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
