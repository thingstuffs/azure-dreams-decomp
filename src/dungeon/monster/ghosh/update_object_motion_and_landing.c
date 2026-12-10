#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/monster/ghosh.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "dungeon/actor/effect.h"
#include "shared/object_node.h"



   /* the 0x2 bytes before arg0 in update_object_motion_and_landing, addressed as arg0[-1] */


typedef struct S_8016E528_3 {
    s16 unk_00;
    s16 unk_02;
} S_8016E528_3;

typedef struct S_8016E528_4 {
    u8 pad_00[0x2];
    u8 unk_02;
} S_8016E528_4;   /* ((motion->unk_18 * 4) + table_base) in update_object_motion_and_landing */

/* Updates object motion, landing interpolation, and removal. */
/* Waits before moving Ghosh's item, checks terrain, then places it using saved item bytes or shrinks its
 * falling sprite. */
void update_object_motion_and_landing(ConditionalSourceEffectBody *motion, ObjectPosition *position, SpriteFrameState *object_arg) {
    SpriteFrameState *object = object_arg;
    u8 item_data[4];
    s32 fall_height;
    s16 move_height;
    s32 world_x;
    s32 world_y;
    s32 y_distance;
    s32 settle_ticks;
    s32 x_distance;
    s32 next_tile;
    s32 tile_y;
    s32 target_y;
    u16 delay_ticks;
    s16 ticks_left;
    u16 scale;
    u16 probe_height;
    u32 tile_distance;
    S_8016E528_3 *direction_step;
    u8 *direction_table;

    if (motion->phase == 3) {
        delay_ticks = motion->phase_timer;
        motion->phase_timer = (u16) (delay_ticks + 1);
        if ((s16) delay_ticks >= 0x38) {
            motion->phase = 0;
            object->flags = (u16) (object->flags & 0xFF7F);
            motion->phase_timer = 0U;
            motion->acceleration_z = 0x14900;
        }
    }
repeat_settling:
    if (motion->phase != 1) {
        goto check_falling;
    }
    if (motion->settle_started == 0) {
        motion->settle_started = (s16) ((u16) motion->settle_started + 1);
        tile_y = motion->tile_y;
        x_distance = position->velocity_x.w.i - motion->tile_x;
        target_y = position->velocity_y.w.i;
        if (x_distance < 0) {
            x_distance = 0 - x_distance;
        }
        y_distance = target_y - tile_y;
        if (y_distance < 0) {
            y_distance = 0 - y_distance;
        }
        tile_distance = x_distance + y_distance;
        switch (tile_distance) {
        case 0:
            settle_ticks = 4;
            break;
        case 1:
            settle_ticks = 8;
            break;
        case 2:
            settle_ticks = 0xC;
            break;
        case 3:
            settle_ticks = 0xE;
            break;
        case 4:
        default:
            settle_ticks = 0x10;
            break;
        }
        motion->phase_timer = settle_ticks;
    }
    ticks_left = motion->phase_timer - 1;
    motion->phase_timer = ticks_left;
    if ((s16) ticks_left != 0) {
        {
            s32 interp_target;
            s32 interp_current;
            interp_target = position->velocity_x.w.i << 6;
            interp_current = position->x.w.i - 0x20;
            position->x.w.i = (s16) ((u16) position->x.w.i
                + (interp_target - interp_current) / (s16) ticks_left);
        }
        {
            s32 interp_target;
            s32 interp_current;
            interp_target = position->velocity_y.w.i << 6;
            interp_current = position->y.w.i - 0x20;
            position->y.w.i = (s16) ((u16) position->y.w.i
                + (interp_target - interp_current) / (s16) motion->phase_timer);
        }
        position->z.w.i = (s16) ((u16) position->z.w.i
            + ((s32) (position->velocity_z.w.i
            - position->z.w.i) / (s16) motion->phase_timer));
    }
    if ((s16) motion->phase_timer <= 0) {
        item_data[0] = motion->item_subtype;
        item_data[1] = motion->item_kind;
        item_data[2] = motion->item_amount;
        item_data[3] = motion->item_flags;
        place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
            position->velocity_z.w.i, (s32)(unsigned long)object->source, item_data);
        goto mark_removed;
    }
    if (object->flags & 0x8000) {
        goto repeat_settling;
    }
    do {
check_falling:
        if (motion->phase != 2) {
            break;
        }
        position->z.v = (s32) (position->z.v
            + motion->velocity_z);
        motion->velocity_z = (s32) (motion->velocity_z + motion->acceleration_z);
        scale = object->scale_y - 0xC8;
        object->scale_y = scale;
        object->scale_x = scale;
        probe_height = (u16)position->z.w.i;
        fall_height = position->z.w.i;
        if (((s16)sample_terrain_surface_height((motion->tile_x << 6) & 0xFFC0,
            (motion->tile_y << 6) & 0xFFC0, probe_height - 0x20) - 7) >= fall_height) {
            continue;
        }
        position->z.w.i = (s16)sample_terrain_surface_height((motion->tile_x << 6) & 0xFFC0,
            (motion->tile_y << 6) & 0xFFC0, (u16) position->z.w.i
            - 0x20);
        position->z.w.frac = 0;
mark_removed:
        NODE_HEADER(motion)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    } while (object->flags & 0x8000);
    do {
            if (motion->phase != 0) {
                return;
            }
            position->x.v = (s32) (position->x.v
                + motion->velocity_x);
            motion->velocity_x = (s32) (motion->velocity_x + motion->acceleration_x);
            position->y.v = (s32) (position->y.v
                + motion->velocity_y);
            {
                void *table_data = ghosh_effect_direction_offsets;
                direction_table = table_data;
            }
            motion->velocity_y = (s32) (motion->velocity_y + motion->acceleration_y);
            direction_step = (S_8016E528_3 *)((motion->direction * 4) + direction_table);
            next_tile = motion->tile_x + direction_step->unk_00;
            world_x = position->x.w.i;
            if (next_tile == (world_x / 64)) {
                next_tile = motion->tile_y + direction_step->unk_02;
                world_y = position->y.w.i;
                if (next_tile == (world_y / 64)) {
                    if (((check_left_tile_and_center_height((u16) position->x.w.i,
                        (u16) position->y.w.i, position->z.w.i) << 0x10) != 0) ||
                        (s16)sample_terrain_surface_height((u16) position->x.w.i,
                        (u16) position->y.w.i, position->z.w.i) >= 0x200) {
                        position->x.v = (s32) (position->x.v
                            - motion->velocity_x);
                        motion->velocity_x = 0;
                        motion->acceleration_x = 0;
                        position->y.v = (s32) (position->y.v
                            - motion->velocity_y);
                        motion->velocity_y = 0;
                        motion->acceleration_y = 0;
                    } else {
                        motion->tile_x = (s8) ((u8) motion->tile_x
                            + *((motion->direction * 4) + direction_table));
                        motion->tile_y = (s8) ((u8) motion->tile_y
                            + ((S_8016E528_4 *)(((motion->direction * 4) + direction_table)))->unk_02);
                    }
                    object->depth_bias = 0;
                }
            }
            position->z.v = (s32) (position->z.v
                + motion->velocity_z);
            motion->velocity_z = (s32) (motion->velocity_z + motion->acceleration_z);
            move_height = position->z.w.i;
            if (((s16)sample_terrain_surface_height(((motion->tile_x << 6) + 0x20) & 0xFFE0,
                ((motion->tile_y << 6) + 0x20) & 0xFFE0, move_height) - 0x10) < move_height) {
                position->z.w.i = (s16)sample_terrain_surface_height(((motion->tile_x << 6)
                    + 0x20) & 0xFFE0, ((motion->tile_y << 6) + 0x20) & 0xFFE0,
                    position->z.w.i);
                position->z.w.frac = 0;
                motion->acceleration_y = 0;
                motion->velocity_y = 0;
                motion->acceleration_x = 0;
                motion->velocity_x = 0;
                motion->phase = (s16) ((u16) motion->phase + 1);
                if ((find_valid_floor_item_position(motion->tile_x, motion->tile_y,
                    (s16) ((u16) position->z.w.i - 0x20), &position->velocity_x.w.i, &position->velocity_y.w.i,
                    &position->velocity_z.w.i) << 0x10) == 0) {
                    motion->phase = 2;
                    motion->velocity_z = 0xFFF80000;
                }
            }
    } while (object->flags & 0x8000);
    return;
}
