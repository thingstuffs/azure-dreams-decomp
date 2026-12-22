#include "common.h"
#include "dungeon/effect/particle/entry_play_sound_if_enabled.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

#include "dungeon/effect/motion.h"

/* Accumulate motion, process the update mode, and mark expired or flagged state. */
void accumulate_effect_motion(SparkMotionBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 update_count;
    s32 more_updates;

    body->remaining_ticks--;
    body->velocity_x = body->velocity_x + body->accel_x;
    body->velocity_y = body->velocity_y + body->accel_y;
    body->velocity_z = body->velocity_z + body->accel_z;
    position->x.v = position->x.v + body->velocity_x;
    position->y.v = position->y.v + body->velocity_y;
    particle_effect_active = 1;
    position->z.v = position->z.v + body->velocity_z;

    switch (body->anim_mode) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        break;
    case 1:
        if (body->anim_period > 0) {
            update_count = 0;
            do {
                advance_sprite_animation_and_textures(sprite);
                update_count++;
                more_updates = update_count < body->anim_period;
            } while (more_updates);
        }
        break;
    case 2:
        body->anim_tick++;
        if ((s16) body->anim_tick >= body->anim_period) {
            advance_sprite_animation_and_textures(sprite);
            body->anim_tick = 0;
        }
        break;
    default:
        break;
    }

    if (body->remaining_ticks <= 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
