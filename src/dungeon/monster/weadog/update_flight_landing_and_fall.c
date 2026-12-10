#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/weadog.h"



typedef struct S_func_80EF1000_2 {
    union {
        s32 unk_00;
        struct {
            u8 pad_00[2];
            union {
                s16 s;
                u16 u;
            } unk_02;
        } half;
    } unk_00;
    union {
        s32 unk_04;
        struct {
            u8 pad_04[2];
            s16 unk_06;
        } half;
    } unk_04;
    union {
        s32 unk_08;
        struct {
            s16 unk_08;
            s16 unk_0A;
        } half;
    } unk_08;
    u8 pad_0C[2];
    s16 unk_0E;
    u8 pad_10[2];
    s16 unk_12;
    u8 pad_14[2];
    s16 unk_16;
} S_func_80EF1000_2;






extern u8 weadog_slot_d_direction_steps[];
extern FlagBlock D_800814A0;


/* Update flight, landing interpolation, and falling motion until completion. */
/* Animates a moving item with directions from weadog_slot_d_direction_steps; places it on the floor or shrinks its falling
 * sprite. */
void update_flight_landing_and_fall(WeadogFlightBody *motion, S_func_80EF1000_2 *position, SpriteFrameState *sprite)
{
    s32 first_pass;
    s8 command[4];
    GridPoint grid[8];
    GridPoint *grid_base;
    s32 fall_height;
    s32 flight_height;
    u16 travel_frames;
    u16 shrink_scale;
    u32 tile_distance;
    s32 interp_goal;


    __builtin_memcpy(grid, weadog_slot_d_direction_steps, 32);

update_travel:
    if (motion->phase == 1) {
        if (motion->phase_timer == 0) {
            motion->phase_timer = (s16)((u16)motion->phase_timer + 1);
            {
                s32 abs_x;
                s32 abs_y;
                s32 map_y;

                abs_x = position->unk_0E;
                abs_y = motion->spawner_tile_x;
                map_y = motion->spawner_tile_y;
                abs_x -= abs_y;
                abs_y = position->unk_12;
                if (abs_x < 0)
                    abs_x = -abs_x;
                abs_y -= map_y;
                if (abs_y < 0)
                    abs_y = -abs_y;
                tile_distance = abs_x + abs_y;
            }
            switch (tile_distance) {
            case 0:
                travel_frames = 4;
                break;
            case 1:
                travel_frames = 8;
                break;
            case 2:
                travel_frames = 12;
                break;
            case 3:
                travel_frames = 14;
                break;
            case 4:
            default:
                travel_frames = 16;
                break;
            }
            motion->travel_frames = travel_frames;
        }
        {
            u32 countdown_raw;
            s32 countdown;
            s32 shifted_countdown;

            countdown_raw = (u16)motion->travel_frames - 1;
            motion->travel_frames = countdown_raw;
            countdown_raw <<= 16;
            shifted_countdown = (s32)countdown_raw;
            countdown = shifted_countdown >> 16;
            if (countdown != 0) {
                s32 interp_current;

                interp_goal = position->unk_0E;
                interp_current = position->unk_00.half.unk_02.s;
                interp_goal *= 64;
                interp_current -= 32;
                interp_goal -= interp_current;
                interp_goal /= countdown;
                position->unk_00.half.unk_02.s += interp_goal;

                {
                    s32 goal = position->unk_12;
                    s32 current = position->unk_04.half.unk_06;
                    s32 ticks = motion->travel_frames;
                    s32 delta;
                    s32 scaled = goal;
                    scaled *= 64;
                    delta = current - 32;
                    interp_goal = scaled - delta;
                    interp_goal /= ticks;
                }
                interp_current = ((u16)position->unk_04.half.unk_06);
                countdown = position->unk_08.half.unk_0A;
                interp_current += interp_goal;

                interp_goal = position->unk_16;
                position->unk_04.half.unk_06 = interp_current;
                interp_goal -= countdown;
                interp_goal /= (s16)motion->travel_frames;
                position->unk_08.half.unk_0A += interp_goal;
            }
        }
        if ((s16)motion->travel_frames <= 0) {
            command[0] = 6;
            command[1] = 12;
            command[2] = 0;
            command[3] = 0;
            place_item_at_valid_floor_position(position->unk_0E, position->unk_12,
                          position->unk_16, sprite->source, command);
            motion->owner->unk_A4.halves.low = 0;
            NODE_HEADER(motion)->flags |= NODE_REMOVE;
            D_800814A0.value |= OBJECT_REMOVE_PENDING;
            return;
        }
        if (sprite->flags & 0x8000)
            goto update_travel;
    }
update_fall:
    if (motion->phase == 2) {
        position->unk_08.unk_08 += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        shrink_scale = sprite->scale_y - 0xC8;
        sprite->scale_y = shrink_scale;
        sprite->scale_x = shrink_scale;
        fall_height = position->unk_08.half.unk_0A;
        if ((s16)sample_terrain_surface_height((motion->spawner_tile_x << 6) & 0xFFC0,
                          (motion->spawner_tile_y << 6) & 0xFFC0,
                          (u16)position->unk_08.half.unk_0A - 0x20) - 7 <
            fall_height) {
            position->unk_08.half.unk_0A = (s16)sample_terrain_surface_height(
                (motion->spawner_tile_x << 6) & 0xFFC0,
                (motion->spawner_tile_y << 6) & 0xFFC0,
                (u16)position->unk_08.half.unk_0A - 0x20);
            position->unk_08.half.unk_08 = 0;
            motion->owner->unk_A4.halves.low = 0;
            NODE_HEADER(motion)->flags |= NODE_REMOVE;
            D_800814A0.value |= OBJECT_REMOVE_PENDING;
            return;
        }
        if (sprite->flags & 0x8000)
            goto update_fall;
    }
    for (first_pass = 1; first_pass || (sprite->flags & 0x8000); first_pass = 0) {
        grid_base = grid;
        if (motion->phase != 0)
            return;
        position->unk_00.unk_00 += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->unk_04.unk_04 += motion->velocity_y;
        {
            s32 coord;
            s32 rounded;
            GridPoint *point;

            coord = motion->velocity_y;
            rounded = motion->acceleration_y;
            interp_goal = motion->direction;
            interp_goal <<= 2;
            point = (GridPoint *)((u8 *)grid_base + interp_goal);
            interp_goal = motion->spawner_tile_x;
            coord += rounded;
            motion->velocity_y = coord;

            coord = point->x;
            rounded = position->unk_00.half.unk_02.s;
            interp_goal += coord;
            if (rounded < 0)
                rounded += 0x3F;
            coord = rounded >> 6;
            if (interp_goal == coord) {
                coord = (u16)point->y;
                rounded = position->unk_04.half.unk_06;
                interp_goal = motion->spawner_tile_y;
                coord = (s16)coord;
                interp_goal += coord;
                if (rounded < 0)
                    rounded += 0x3F;
                coord = rounded >> 6;
                if (interp_goal == coord) {
                    if ((check_left_tile_and_center_height(position->unk_00.half.unk_02.u, ((u16)position->unk_04.half.unk_06), position->unk_08.half.unk_0A) << 16) != 0 ||
                        (s16)sample_terrain_surface_height(position->unk_00.half.unk_02.u, ((u16)position->unk_04.half.unk_06),
                                          position->unk_08.half.unk_0A) >= 0x200) {
                        position->unk_00.unk_00 -= motion->velocity_x;
                        motion->velocity_x = 0;
                        motion->acceleration_x = 0;
                        position->unk_04.unk_04 -= motion->velocity_y;
                        motion->velocity_y = 0;
                        motion->acceleration_y = 0;
                    } else {
                        motion->spawner_tile_x +=
                            *(u8 *)&((GridPoint *)((u8 *)grid_base + (motion->direction << 2)))->x;
                        motion->spawner_tile_y +=
                            *(u8 *)&((GridPoint *)((u8 *)grid_base + (motion->direction << 2)))->y;
                    }
                    sprite->depth_bias = 0;
                }
            }
        }
        position->unk_08.unk_08 += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        flight_height = position->unk_08.half.unk_0A;
        if ((s16)sample_terrain_surface_height((motion->spawner_tile_x << 6) & 0xFFC0, (motion->spawner_tile_y << 6) & 0xFFC0,
            (u16)position->unk_08.half.unk_0A - 0x20) - 0x10 < flight_height) {
            position->unk_08.half.unk_0A = (s16)sample_terrain_surface_height(
                (motion->spawner_tile_x << 6) & 0xFFC0,
                (motion->spawner_tile_y << 6) & 0xFFC0,
                (u16)position->unk_08.half.unk_0A - 0x20);
            position->unk_08.half.unk_08 = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase = (s16)((u16)motion->phase + 1);
            if ((find_valid_floor_item_position(motion->spawner_tile_x, motion->spawner_tile_y,
                               (s16)((u16)position->unk_08.half.unk_0A - 0x20),
                               &position->unk_0E, &position->unk_12,
                               &position->unk_16) << 16) != 0)
            return;
            motion->phase = 2;
            motion->velocity_z = (s32)0xFFF80000;
            return;
        }
    }
    return;
}

