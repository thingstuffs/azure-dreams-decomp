#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/weadog.h"
#include "sdk/abs.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"


/* Flies a thrown item from tile to tile, homes it on its landing tile and places it there, or shrinks it
 * as it falls when no landing tile is free. */
void advance_item_flight_to_floor(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 first_pass;
    DungeonItemEntry command;
    SignedPair16 tile_steps[8];
    s32 fall_height;
    s32 move_height;
    u16 travel_frames;
    u32 tile_distance;

    __builtin_memcpy(tile_steps, weadog_slot_g_direction_steps, sizeof(tile_steps));

interpolate:
    if (motion->phase == 1) {
        if (motion->phase_timer == 0) {
            motion->phase_timer++;

            tile_distance = abs(position->velocity_x.w.i - motion->spawner_tile_x) +
                abs(position->velocity_y.w.i - motion->spawner_tile_y);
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

        if (--motion->travel_frames != 0) {
            position->x.w.i += (position->velocity_x.w.i * 64 + 32 - position->x.w.i) / motion->travel_frames;
            position->y.w.i += (position->velocity_y.w.i * 64 + 32 - position->y.w.i) / motion->travel_frames;
            position->z.w.i += (position->velocity_z.w.i - position->z.w.i) / motion->travel_frames;
        }
        if (motion->travel_frames <= 0) {
            command.subtype = ITEM_MEAT;
            command.kind = ITEM_KIND_GOODS;
            command.amount = 0;
            command.flags = 0;
            place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
                          position->velocity_z.w.i, sprite->source, &command);
            motion->owner->action_data.halves.low = 0;
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN)
            goto interpolate;
    }
fall:
    if (motion->phase == 2) {
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        sprite->scale_x = sprite->scale_y -= 0xC8;
        fall_height = position->z.w.i;
        if (sample_terrain_surface_height(tile_origin(motion->spawner_tile_x), tile_origin(motion->spawner_tile_y),
                          position->z.w.i - 0x20) - 7 <
            fall_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->spawner_tile_x),
                tile_origin(motion->spawner_tile_y),
                position->z.w.i - 0x20);
            position->z.w.frac = 0;
            motion->owner->action_data.halves.low = 0;
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN)
            goto fall;
    }
    for (first_pass = 1; first_pass || (sprite->flags & SPRITE_OFFSCREEN); first_pass = 0) {
        if (motion->phase != 0)
            return;
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
        motion->velocity_y += motion->acceleration_y;
        if (motion->spawner_tile_x + tile_steps[motion->direction].x == position->x.w.i / TILE_SIZE &&
            motion->spawner_tile_y + tile_steps[motion->direction].y == position->y.w.i / TILE_SIZE) {
            if (check_left_tile_and_center_height(position->x.w.i, position->y.w.i,
                position->z.w.i) != 0 ||
                sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                  position->z.w.i) >= TERRAIN_NO_FLOOR) {
                position->x.v -= motion->velocity_x;
                motion->velocity_x = 0;
                motion->acceleration_x = 0;
                position->y.v -= motion->velocity_y;
                motion->velocity_y = 0;
                motion->acceleration_y = 0;
            } else {
                motion->spawner_tile_x += tile_steps[motion->direction].x;
                motion->spawner_tile_y += tile_steps[motion->direction].y;
            }
            sprite->depth_bias = 0;
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        move_height = position->z.w.i;
        if (sample_terrain_surface_height(tile_origin(motion->spawner_tile_x), tile_origin(motion->spawner_tile_y),
            position->z.w.i - 0x20) - 0x10 < move_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->spawner_tile_x),
                tile_origin(motion->spawner_tile_y),
                position->z.w.i - 0x20);
            position->z.w.frac = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase++;
            if (find_valid_floor_item_position(motion->spawner_tile_x, motion->spawner_tile_y,
                               position->z.w.i - 0x20,
                               &position->velocity_x.w.i, &position->velocity_y.w.i,
                               &position->velocity_z.w.i) != 0)
                return;
            motion->phase = 2;
            motion->velocity_z = -0x80000;
            return;
        }
    }
}

