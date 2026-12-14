#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/barong.h"


/* Update motion and terrain collisions, then settle at a target or finish falling. */
/* Moves an item through terrain checks, settles it using four saved item bytes, or shrinks its falling
 * sprite. */
void update_tossed_item_motion(TossedItemMotionBody *motion, ObjectPosition *position, SpriteFrameState *object_arg)
{
    SpriteFrameState *object = object_arg;
    u8 colors[4];
    s32 move_frames;
    s32 fall_height;
    s32 flight_height;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    s32 cell_y;
    s16 frames_left;
    u16 next_scale;
    u16 height;
    u16 height_2;
    u32 tile_distance;
    BarongDirectionVector *direction;
    BarongDirectionVector *directions;
    s32 target_cell_y;
    s32 next_cell_x;
    s32 next_cell_y;

settle:
    if (motion->phase == 1) {
        if (motion->settle_started == 0) {
            motion->settle_started = motion->settle_started + 1;
            cell_y = motion->cell_y;
            dx = position->velocity_x.w.i - motion->cell_x;
            target_cell_y = position->velocity_y.w.i;
            if (dx < 0) {
                dx = -dx;
            }
            dy = target_cell_y - cell_y;
            if (dy < 0) {
                dy = -dy;
            }
            tile_distance = dx + dy;
            switch (tile_distance) {
            case 0:
                move_frames = 4;
                break;
            case 1:
                move_frames = 8;
                break;
            case 2:
                move_frames = 0xC;
                break;
            case 3:
                move_frames = 0xE;
                break;
            case 4:
            default:
                move_frames = 0x10;
                break;
            }
            motion->settle_frames = move_frames;
        }
        frames_left = motion->settle_frames - 1;
        motion->settle_frames = frames_left;
        if (frames_left != 0) {
            {
                s32 step_x;
                s32 offset_x;
                step_x = position->velocity_x.w.i << 6;
                offset_x = position->x.w.i - 0x20;
                position->x.w.i = (u16)position->x.w.i + (step_x
                    - offset_x) / frames_left;
            }
            {
                s32 step_y;
                s32 offset_y;
                step_y = position->velocity_y.w.i << 6;
                offset_y = position->y.w.i - 0x20;
                position->y.w.i = (u16)position->y.w.i + (step_y
                    - offset_y) / motion->settle_frames;
            }
            position->z.w.i = (u16)position->z.w.i +
                ((position->velocity_z.w.i
                    - position->z.w.i) / motion->settle_frames);
        }
        if (motion->settle_frames <= 0) {
            colors[0] = motion->item.subtype;
            colors[1] = motion->item.kind;
            colors[2] = motion->item.amount;
            colors[3] = motion->item.flags;
            place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
                          position->velocity_z.w.i, (s32)(unsigned long)object->source, colors);
            NODE_HEADER(motion)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        if (object->flags & 0x8000) {
            goto settle;
        }
    }
fall:
    if (motion->phase == 2) {
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->acceleration_z;
        next_scale = object->scale_y - 0xC8;
        object->scale_y = next_scale;
        object->scale_x = next_scale;
        {
            s32 fall_cell_x;
            s32 fall_cell_y;
            fall_cell_x = motion->cell_x;
            fall_cell_y = motion->cell_y;
            height = (u16)position->z.w.i;
            fall_height = position->z.w.i;
            if (((s16)sample_terrain_surface_height((fall_cell_x << 6) & 0xFFC0,
                               (fall_cell_y << 6) & 0xFFC0,
                               height - 0x20) - 7) < fall_height) {
                position->z.w.i = (s16)sample_terrain_surface_height(
                    (motion->cell_x << 6) & 0xFFC0,
                    (motion->cell_y << 6) & 0xFFC0,
                    (u16)position->z.w.i - 0x20);
                position->z.w.frac = 0;
                NODE_HEADER(motion)->flags |= 0x8000;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                return;
            }
        }
        if (object->flags & 0x8000) {
            goto fall;
        }
    }

    do {
        if (motion->phase != 0) {
            return;
        }
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
        {
            s32 velocity_y;
            s32 accel_y;
            velocity_y = motion->velocity_y;
            accel_y = motion->acceleration_y;
            velocity_y += accel_y;
            directions = barong_direction_vectors;
            motion->velocity_y = velocity_y;
        }
        direction = &directions[motion->direction];
        next_cell_x = motion->cell_x + direction->x;
        x = position->x.w.i;
        if (next_cell_x == (x / 64)) {
            next_cell_y = motion->cell_y + direction->y;
            y = position->y.w.i;
            if (next_cell_y == (y / 64)) {
                if (((check_left_tile_and_center_height((u16)position->x.w.i,
                    (u16)position->y.w.i,
                                   position->z.w.i) << 16) != 0) ||
                    (s16)sample_terrain_surface_height((u16)position->x.w.i,
                        (u16)position->y.w.i,
                                  position->z.w.i) >= 0x200) {
                    position->x.v -= motion->velocity_x;
                    motion->velocity_x = 0;
                    motion->acceleration_x = 0;
                    position->y.v -= motion->velocity_y;
                    motion->velocity_y = 0;
                    motion->acceleration_y = 0;
                } else {
                    motion->cell_x += (u8)directions[motion->direction].x;
                    motion->cell_y += (u8)directions[motion->direction].y;
                }
                object->depth_bias = 0;
            }
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->acceleration_z;
        height_2 = (u16)position->z.w.i;
        flight_height = position->z.w.i;
        if (((s16)sample_terrain_surface_height((motion->cell_x << 6) & 0xFFC0,
                           (motion->cell_y << 6) & 0xFFC0,
                           height_2 - 0x20) - 0x10) < flight_height) {
            position->z.w.i = (s16)sample_terrain_surface_height(
                (motion->cell_x << 6) & 0xFFC0,
                (motion->cell_y << 6) & 0xFFC0,
                (u16)position->z.w.i - 0x20);
            position->z.w.frac = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase = motion->phase + 1;
            if ((find_valid_floor_item_position(motion->cell_x, motion->cell_y,
                               (s16)((u16)position->z.w.i - 0x20),
                               &position->velocity_x.w.i,
                               &position->velocity_y.w.i,
                               &position->velocity_z.w.i) << 16) == 0) {
                motion->phase = 2;
                motion->velocity_z = 0xFFF80000;
            }
        }
    } while (object->flags & 0x8000);
}
