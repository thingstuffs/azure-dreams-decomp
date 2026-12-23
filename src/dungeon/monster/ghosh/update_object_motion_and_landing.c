#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/monster/ghosh.h"
#include "shared/object_flags.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"
#include "sdk/abs.h"
#include "dungeon/level/movement_limits.h"

/* Waits before moving Ghosh's item, checks terrain, then places it using saved item bytes or shrinks its
 * falling sprite. */
void update_object_motion_and_landing(ConditionalSourceEffectBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    DungeonItemEntry item_data;
    s32 fall_height;
    s16 move_height;
    s16 ticks_left;
    SignedPair16 *direction_step;
    SignedPair16 *direction_table;

    if (motion->phase == 3) {
        if (motion->phase_timer++ >= 0x38) {
            motion->phase = 0;
            sprite->flags &= ~SPRITE_HIDDEN;
            motion->phase_timer = 0;
            motion->acceleration_z = 0x14900;
        }
    }
repeat_settling:
    if (motion->phase != 1) {
        goto check_falling;
    }
    if (motion->settle_started == 0) {
        motion->settle_started++;
        switch (abs(position->velocity_x.w.i - motion->tile_x) + abs(position->velocity_y.w.i - motion->tile_y)) {
        case 0:
            motion->phase_timer = 4;
            break;
        case 1:
            motion->phase_timer = 8;
            break;
        case 2:
            motion->phase_timer = 0xC;
            break;
        case 3:
            motion->phase_timer = 0xE;
            break;
        case 4:
        default:
            motion->phase_timer = 0x10;
            break;
        }
    }
    ticks_left = --motion->phase_timer;
    if (ticks_left != 0) {
        s32 interp_target_x;
        s32 current_x;
        s32 interp_target_y;
        s32 current_y;

        interp_target_x = position->velocity_x.w.i << 6;
        current_x = position->x.w.i - TILE_SIZE / 2;
        position->x.w.i = (position->x.w.i
            + (interp_target_x - current_x) / ticks_left);
        interp_target_y = position->velocity_y.w.i << 6;
        current_y = position->y.w.i - TILE_SIZE / 2;
        position->y.w.i = (position->y.w.i
            + (interp_target_y - current_y) / motion->phase_timer);
        position->z.w.i = (position->z.w.i
            + ((position->velocity_z.w.i
            - position->z.w.i) / motion->phase_timer));
    }
    if (motion->phase_timer <= 0) {
        item_data.subtype = motion->item_subtype;
        item_data.kind = motion->item_kind;
        item_data.amount = motion->item_amount;
        item_data.flags = motion->item_flags;
        place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
            position->velocity_z.w.i, sprite->source, &item_data);
        goto mark_removed;
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        goto repeat_settling;
    }
    do {
check_falling:
        if (motion->phase != 2) {
            break;
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->acceleration_z;
        sprite->scale_y -= 0xC8;
        sprite->scale_x = sprite->scale_y;
        fall_height = position->z.w.i;
        if ((sample_terrain_surface_height(tile_origin(motion->tile_x), tile_origin(motion->tile_y),
            position->z.w.i - 0x20) - 7) >= fall_height) {
            continue;
        }
        position->z.w.i = sample_terrain_surface_height(tile_origin(motion->tile_x), tile_origin(motion->tile_y),
            position->z.w.i
            - 0x20);
        position->z.w.frac = 0;
mark_removed:
        NODE_MARK_REMOVE(motion);
        return;
    } while (sprite->flags & SPRITE_OFFSCREEN);
    do {
            if (motion->phase != 0) {
                return;
            }
            position->x.v += motion->velocity_x;
            motion->velocity_x += motion->acceleration_x;
            position->y.v += motion->velocity_y;
            direction_table = ghosh_effect_direction_offsets;
            motion->velocity_y += motion->acceleration_y;
            direction_step = &direction_table[motion->direction];
            if (motion->tile_x + direction_step->x == position->x.w.i / 64) {
                if (motion->tile_y + direction_step->y == position->y.w.i / 64) {
                    if ((check_left_tile_and_center_height(position->x.w.i, position->y.w.i, position->z.w.i) != 0) ||
                        sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i) >= TERRAIN_NO_FLOOR) {
                        position->x.v -= motion->velocity_x;
                        motion->velocity_x = 0;
                        motion->acceleration_x = 0;
                        position->y.v -= motion->velocity_y;
                        motion->velocity_y = 0;
                        motion->acceleration_y = 0;
                    } else {
                        motion->tile_x += ghosh_effect_direction_offsets[motion->direction].x;
                        motion->tile_y += ghosh_effect_direction_offsets[motion->direction].y;
                    }
                    sprite->depth_bias = 0;
                }
            }
            position->z.v += motion->velocity_z;
            motion->velocity_z += motion->acceleration_z;
            move_height = position->z.w.i;
            if ((sample_terrain_surface_height(tile_center(motion->tile_x), tile_center(motion->tile_y),
                move_height) - 0x10) < move_height) {
                position->z.w.i = sample_terrain_surface_height(tile_center(motion->tile_x),
                    tile_center(motion->tile_y),
                    position->z.w.i);
                position->z.w.frac = 0;
                motion->acceleration_y = 0;
                motion->velocity_y = 0;
                motion->acceleration_x = 0;
                motion->velocity_x = 0;
                motion->phase++;
                if (find_valid_floor_item_position(motion->tile_x, motion->tile_y,
                    position->z.w.i - 0x20, &position->velocity_x.w.i, &position->velocity_y.w.i,
                    &position->velocity_z.w.i) == 0) {
                    motion->phase = 2;
                    motion->velocity_z = -0x80000;
                }
            }
    } while (sprite->flags & SPRITE_OFFSCREEN);
}
