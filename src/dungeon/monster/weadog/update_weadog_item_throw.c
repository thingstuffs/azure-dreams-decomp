#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/weadog.h"



extern FlagBlock D_800814A0;


/* Advance motion through travel, landing interpolation, and falling. */
/* Animates a moving item with directions from weadog_slot_c_direction_steps; places it on the floor or shrinks its falling
 * sprite. */
void update_weadog_item_throw(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *animation)
{
    s8 command[4];
    GridPoint directions[8];
    GridPoint *direction_base;
    s32 fall_height;
    s32 height;
    u16 duration;
    u16 scale;
    u32 distance;
    s32 interp_goal;


    /* The original copy makes no alignment assumption about its source. */
    const void *source_steps = weadog_slot_c_direction_steps;

    __builtin_memcpy(directions, source_steps, sizeof(directions));

    for (;;) {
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
                    distance = abs_x + abs_y;
                }
                switch (distance) {
                case 0:
                    duration = 4;
                    break;
                case 1:
                    duration = 8;
                    break;
                case 2:
                    duration = 12;
                    break;
                case 3:
                    duration = 14;
                    break;
                case 4:
                default:
                    duration = 16;
                    break;
                }
                motion->travel_frames = duration;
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
                    interp_current = ((u16)position->x.w.i);
                    interp_current += interp_goal;
                    position->x.w.i = interp_current;

                    interp_goal = position->velocity_y.w.i;
                    interp_current = position->y.w.i;
                    countdown = motion->travel_frames;
                    interp_goal = interp_goal * 64;
                    interp_current -= 32;
                    interp_goal -= interp_current;
                    interp_goal /= countdown;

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
                              position->velocity_z.w.i, animation->source, command);
                motion->owner->unk_A4.halves.low = 0;
                NODE_HEADER(motion)->flags |= NODE_REMOVE;
                D_800814A0.value |= OBJECT_REMOVE_PENDING;
                return;
            }
            if (animation->flags & 0x8000)
                continue;
        }
fall:
        if (motion->phase == 2) {
            position->z.v += motion->velocity_z;
            motion->velocity_z += motion->gravity;
            scale = animation->scale_y - 0xC8;
            animation->scale_y = scale;
            animation->scale_x = scale;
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
            if (animation->flags & 0x8000)
                goto fall;
        }
move:
        direction_base = directions;
        if (motion->phase != 0)
            return;
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
        {
            s32 coord;
            s32 rounded;
            GridPoint *step;

            coord = motion->velocity_y;
            interp_goal = motion->direction;
            interp_goal <<= 2;
            rounded = motion->acceleration_y;
            step = (GridPoint *)((u8 *)direction_base + interp_goal);
            interp_goal = motion->spawner_tile_x;
            coord += rounded;
            motion->velocity_y = coord;

            coord = step->x;
            rounded = position->x.w.i;
            interp_goal += coord;
            if (rounded < 0)
                rounded += 0x3F;
            coord = rounded >> 6;
            if (interp_goal == coord) {
                coord = (u16)step->y;
                rounded = position->y.w.i;
                interp_goal = motion->spawner_tile_y;
                coord = (s16)coord;
                interp_goal += coord;
                if (rounded < 0)
                    rounded += 0x3F;
                coord = rounded >> 6;
                if (interp_goal == coord) {
                    if ((check_left_tile_and_center_height(((u16)position->x.w.i), ((u16)position->y.w.i),
                        position->z.w.i) << 16) != 0 ||
                        (s16)sample_terrain_surface_height(((u16)position->x.w.i), ((u16)position->y.w.i),
                                          position->z.w.i) >= 0x200) {
                        position->x.v -= motion->velocity_x;
                        motion->velocity_x = 0;
                        motion->acceleration_x = 0;
                        position->y.v -= motion->velocity_y;
                        motion->velocity_y = 0;
                        motion->acceleration_y = 0;
                    } else {
                        motion->spawner_tile_x +=
                            *(u8 *)&((GridPoint *)((u8 *)direction_base + (motion->direction << 2)))->x;
                        motion->spawner_tile_y +=
                            *(u8 *)&((GridPoint *)((u8 *)direction_base + (motion->direction << 2)))->y;
                    }
                    animation->depth_bias = 0;
                }
            }
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        height = position->z.w.i;
        if ((s16)sample_terrain_surface_height((motion->spawner_tile_x << 6) & 0xFFC0, (motion->spawner_tile_y << 6) & 0xFFC0,
            (u16)position->z.w.i - 0x20) - 0x10 < height) {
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
        if (animation->flags & 0x8000)
            goto move;
        return;
    }
}

