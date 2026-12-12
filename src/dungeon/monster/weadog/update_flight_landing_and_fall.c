#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/weadog.h"



extern FlagBlock D_800814A0;


/* Update flight, landing interpolation, and falling motion until completion. */
/* Animates a moving item with directions from weadog_slot_d_direction_steps; places it on the floor or shrinks its falling
 * sprite. */
void update_flight_landing_and_fall(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite)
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


    /* The original copy makes no alignment assumption about its source. */
    const void *source_steps = weadog_slot_d_direction_steps;

    __builtin_memcpy(grid, source_steps, sizeof(grid));

update_travel:
    if (motion->phase == 1) {
        if (motion->phase_timer == 0) {
            motion->phase_timer = (s16)((u16)motion->phase_timer + 1);
            {
                s32 abs_x;
                s32 abs_y;
                s32 map_y;

                abs_x = position->velocity_x.w.i;
                abs_y = motion->spawner_tile_x;
                map_y = motion->spawner_tile_y;
                abs_x -= abs_y;
                abs_y = position->velocity_y.w.i;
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

                interp_goal = position->velocity_x.w.i;
                interp_current = position->x.w.i;
                interp_goal *= 64;
                interp_current -= 32;
                interp_goal -= interp_current;
                interp_goal /= countdown;
                position->x.w.i += interp_goal;

                {
                    s32 goal = position->velocity_y.w.i;
                    s32 current = position->y.w.i;
                    s32 ticks = motion->travel_frames;
                    s32 delta;
                    s32 scaled = goal;
                    scaled *= 64;
                    delta = current - 32;
                    interp_goal = scaled - delta;
                    interp_goal /= ticks;
                }
                interp_current = ((u16)position->y.w.i);
                countdown = position->z.w.i;
                interp_current += interp_goal;

                interp_goal = position->velocity_z.w.i;
                position->y.w.i = interp_current;
                interp_goal -= countdown;
                interp_goal /= (s16)motion->travel_frames;
                position->z.w.i += interp_goal;
            }
        }
        if ((s16)motion->travel_frames <= 0) {
            command[0] = 6;
            command[1] = 12;
            command[2] = 0;
            command[3] = 0;
            place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
                          position->velocity_z.w.i, sprite->source, command);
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
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        shrink_scale = sprite->scale_y - 0xC8;
        sprite->scale_y = shrink_scale;
        sprite->scale_x = shrink_scale;
        fall_height = position->z.w.i;
        if ((s16)sample_terrain_surface_height((motion->spawner_tile_x << 6) & 0xFFC0,
                          (motion->spawner_tile_y << 6) & 0xFFC0,
                          (u16)position->z.w.i - 0x20) - 7 <
            fall_height) {
            position->z.w.i = (s16)sample_terrain_surface_height(
                (motion->spawner_tile_x << 6) & 0xFFC0,
                (motion->spawner_tile_y << 6) & 0xFFC0,
                (u16)position->z.w.i - 0x20);
            position->z.w.frac = 0;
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
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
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
            rounded = position->x.w.i;
            interp_goal += coord;
            if (rounded < 0)
                rounded += 0x3F;
            coord = rounded >> 6;
            if (interp_goal == coord) {
                coord = (u16)point->y;
                rounded = position->y.w.i;
                interp_goal = motion->spawner_tile_y;
                coord = (s16)coord;
                interp_goal += coord;
                if (rounded < 0)
                    rounded += 0x3F;
                coord = rounded >> 6;
                if (interp_goal == coord) {
                    if ((check_left_tile_and_center_height((u16)position->x.w.i, ((u16)position->y.w.i), position->z.w.i) << 16) != 0 ||
                        (s16)sample_terrain_surface_height((u16)position->x.w.i, ((u16)position->y.w.i),
                                          position->z.w.i) >= 0x200) {
                        position->x.v -= motion->velocity_x;
                        motion->velocity_x = 0;
                        motion->acceleration_x = 0;
                        position->y.v -= motion->velocity_y;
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
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        flight_height = position->z.w.i;
        if ((s16)sample_terrain_surface_height((motion->spawner_tile_x << 6) & 0xFFC0, (motion->spawner_tile_y << 6) & 0xFFC0,
            (u16)position->z.w.i - 0x20) - 0x10 < flight_height) {
            position->z.w.i = (s16)sample_terrain_surface_height(
                (motion->spawner_tile_x << 6) & 0xFFC0,
                (motion->spawner_tile_y << 6) & 0xFFC0,
                (u16)position->z.w.i - 0x20);
            position->z.w.frac = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase = (s16)((u16)motion->phase + 1);
            if ((find_valid_floor_item_position(motion->spawner_tile_x, motion->spawner_tile_y,
                               (s16)((u16)position->z.w.i - 0x20),
                               &position->velocity_x.w.i, &position->velocity_y.w.i,
                               &position->velocity_z.w.i) << 16) != 0)
            return;
            motion->phase = 2;
            motion->velocity_z = (s32)0xFFF80000;
            return;
        }
    }
    return;
}

