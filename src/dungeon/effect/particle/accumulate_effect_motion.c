#include "common.h"
#include "dungeon/effect/particle/entry_play_sound_if_enabled.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

#include "dungeon/effect/motion.h"

/* Accumulate motion, process the update mode, and mark expired or flagged state. */
void accumulate_effect_motion(SparkMotionBody *state, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 update_count;
    s32 more_updates;
    u16 next_tick;

    state->remaining_ticks = state->remaining_ticks - 1;
    state->velocity_x = state->velocity_x + state->accel_x;
    state->velocity_y = state->velocity_y + state->accel_y;
    state->velocity_z = state->velocity_z + state->accel_z;
    position->x.v = position->x.v + state->velocity_x;
    position->y.v = position->y.v + state->velocity_y;
    particle_effect_active = 1;
    position->z.v = position->z.v + state->velocity_z;

    switch (state->anim_mode) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        break;
    case 1:
        if (state->anim_period > 0) {
            update_count = 0;
            do {
                advance_sprite_animation_and_textures(sprite);
                update_count = update_count + 1;
                more_updates = update_count < state->anim_period;
            } while (more_updates);
        }
        break;
    case 2:
        next_tick = state->anim_tick + 1;
        state->anim_tick = next_tick;
        if ((s16) next_tick >= state->anim_period) {
            advance_sprite_animation_and_textures(sprite);
            state->anim_tick = 0;
        }
        break;
    default:
        break;
    }

    if (state->remaining_ticks <= 0) {
        NODE_HEADER(state)->flags = NODE_HEADER(state)->flags | NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_HEADER(state)->flags = NODE_HEADER(state)->flags | NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
