#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/monster/blume.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"



/* Update effect motion, collisions, sprite growth, and timed fading. */
void update_growing_colliding_effect(GrowingCollidingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 move_height;
    s32 fade_height;
    s32 phase;
    s32 fade_level;

    if (effect->phase == 0) {
        position->x.v += effect->velocity_x;
        effect->velocity_x = (effect->velocity_x * 2) / 3;
        if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
            position->z.w.i) != 0) {
            position->x.v -= effect->velocity_x;
            effect->velocity_x = 0;
            effect->acceleration_x = 0;
        }
        position->y.v += effect->velocity_y;
        effect->velocity_y = (effect->velocity_y * 2) / 3;
        if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
            position->z.w.i) != 0) {
            position->y.v -= effect->velocity_y;
            effect->velocity_y = 0;
            effect->acceleration_y = 0;
        }
        position->z.v += effect->velocity_z;
        effect->velocity_z += effect->acceleration_z;
        move_height = position->z.w.i;
        if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            (u16)position->z.w.i - 4) - 0x10) < move_height) {
            effect->velocity_z = 0;
            position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                (u16)position->z.w.i - 4)
            - 0x11;
            position->z.w.frac = 0;
            if (effect->phase_latch == 0) {
                effect->phase_latch = 1;
                effect->ticks_left = 0;
            }
        }
        effect->tick_count++;
        if (!((s16)effect->tick_count & 3)) {
            advance_sprite_animation_and_textures(sprite);
        }
        sprite->scale_x += 0x64;
        if ((u32)((s16)sprite->scale_x & 0xFFFF) >= 0x2001U) {
            sprite->scale_x = 0x2000;
        }
        sprite->scale_y += 0x64;
        if ((u32)((s16)sprite->scale_y & 0xFFFF) >= 0x2001U) {
            sprite->scale_y = 0x2000;
        }
        effect->ticks_left--;
        if ((s16)effect->ticks_left <= 0) {
            effect->phase_latch = 0;
            effect->phase++;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    phase = effect->phase;
    if (phase == 1) {
        if (effect->phase_latch == 0) {
            effect->phase_latch = phase;
            effect->ticks_left = 0x14;
            effect->tick_count = 0x14;
            effect->velocity_x = effect->velocity_y = 0;
        }
        sprite->scale_x += 0xC8;
        if ((u32)((s16)sprite->scale_x & 0xFFFF) >= 0x2001U) {
            sprite->scale_x = 0x2000;
        }
        sprite->scale_y += 0xC8;
        if ((u32)((s16)sprite->scale_y & 0xFFFF) >= 0x2001U) {
            sprite->scale_y = 0x2000;
        }
        position->z.v += effect->velocity_z;
        effect->velocity_z += effect->acceleration_z;
        fade_height = position->z.w.i;
        if ((sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            (u16)position->z.w.i - 4) - 0x10) < fade_height) {
            effect->velocity_z = 0;
            position->z.w.i = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                (u16)position->z.w.i - 4)
            - 0x11;
            position->z.w.frac = 0;
            if (effect->phase_latch == 0) {
                effect->phase_latch = phase;
                effect->ticks_left = 0;
            }
        }
        fade_level = ((s16)effect->ticks_left << 7) / (s16)effect->tick_count;
        sprite->color.c.b = 0;
        sprite->color.c.r = sprite->color.c.g = fade_level;
        effect->ticks_left--;
        if ((s16)effect->ticks_left <= 0) {
            (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
