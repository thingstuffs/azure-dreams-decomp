#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/monster/blume.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "slus.h"

/* GrowingCollidingEffectBody.phase_latch guards one-time work within each particle phase. */
enum BlumeParticleLatch {
    BLUME_PARTICLE_LATCH_ARMED = 0, /* Ground contact may still change the timer */
    BLUME_PARTICLE_LATCH_USED = 1, /* Keep later contacts or updates from resetting the timer in this phase */
};

/* Update effect motion, collisions, sprite growth, and timed fading.
 * BUG: the velocity is already cut to two thirds when a hit takes the step back in x or y, so a third of the step
 * stays and the sprite ends less than six units nearer the wall. */
void update_growing_colliding_effect(GrowingCollidingEffectBody *effect, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    s32 move_height;
    s32 fade_height;
    s32 phase;
    s32 fade_level;

    if (effect->phase == BLUME_PARTICLE_MOVE) {
        position->x.v += effect->velocity_x;
        effect->velocity_x = (effect->velocity_x * 2) / 3;
        if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                                                 position->z.w.i) != 0) {
            position->x.v -= effect->velocity_x;
            effect->velocity_x = 0;
            effect->acceleration_x = 0;
        }
        position->y.v += effect->velocity_y;
        effect->velocity_y = (effect->velocity_y * 2) / 3;
        if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
                                                 position->z.w.i) != 0) {
            position->y.v -= effect->velocity_y;
            effect->velocity_y = 0;
            effect->acceleration_y = 0;
        }
        position->z.v += effect->velocity_z;
        effect->velocity_z += effect->acceleration_z;
        move_height = position->z.w.i;
        if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 0x10) <
            move_height) {
            effect->velocity_z = 0;
            position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                            position->z.w.i - 4) -
                              17;
            position->z.w.frac = 0;
            if (effect->phase_latch == BLUME_PARTICLE_LATCH_ARMED) {
                effect->phase_latch = BLUME_PARTICLE_LATCH_USED;
                effect->ticks_left = 0;
            }
        }
        effect->animation_ticks_or_fade_duration++;
        if (!(effect->animation_ticks_or_fade_duration & 3)) {
            advance_sprite_animation_and_textures(sprite);
        }
        sprite->scale_x += 0x64;
        if (sprite->scale_x >= 0x2001) {
            sprite->scale_x = ONE * 2;
        }
        sprite->scale_y += 0x64;
        if (sprite->scale_y >= 0x2001) {
            sprite->scale_y = ONE * 2;
        }
        effect->ticks_left--;
        if (effect->ticks_left <= 0) {
            effect->phase_latch = BLUME_PARTICLE_LATCH_ARMED;
            effect->phase++;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    phase = effect->phase;
    if (phase == BLUME_PARTICLE_FADE) {
        if (effect->phase_latch == BLUME_PARTICLE_LATCH_ARMED) {
            effect->phase_latch = phase;
            effect->ticks_left = 20;
            effect->animation_ticks_or_fade_duration = 20;
            effect->velocity_x = effect->velocity_y = 0;
        }
        sprite->scale_x += 0xC8;
        if (sprite->scale_x >= 0x2001) {
            sprite->scale_x = ONE * 2;
        }
        sprite->scale_y += 0xC8;
        if (sprite->scale_y >= 0x2001) {
            sprite->scale_y = ONE * 2;
        }
        position->z.v += effect->velocity_z;
        effect->velocity_z += effect->acceleration_z;
        fade_height = position->z.w.i;
        if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i - 4) - 0x10) <
            fade_height) {
            effect->velocity_z = 0;
            position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                            position->z.w.i - 4) -
                              17;
            position->z.w.frac = 0;
            if (effect->phase_latch == BLUME_PARTICLE_LATCH_ARMED) {
                effect->phase_latch = phase;
                effect->ticks_left = 0;
            }
        }
        fade_level = (effect->ticks_left << 7) / effect->animation_ticks_or_fade_duration;
        sprite->color.c.b = 0;
        sprite->color.c.r = sprite->color.c.g = fade_level;
        effect->ticks_left--;
        if (effect->ticks_left <= 0) {
            (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
