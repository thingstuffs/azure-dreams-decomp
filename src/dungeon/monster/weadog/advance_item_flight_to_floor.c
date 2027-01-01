#include "shared/object_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "shared/object_links.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/weadog.h"
#include "sdk/abs.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Flies a thrown item from tile to tile, homes it on its landing tile and places it there, or shrinks it
 * as it falls when no landing tile is free. */
void update_item_flight_to_floor(WeadogFlightBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 first_pass;
    DungeonItemEntry meat;
    SignedPair16 tile_steps[DIRECTION_COUNT] = {
        { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
    };
    s32 fall_height;
    s32 move_height;
    u16 travel_frames;
    u32 tile_distance;

interpolate:
    if (motion->phase == WEADOG_FLIGHT_LAND) {
        if (motion->travel_started == 0) {
            motion->travel_started++;

            tile_distance = abs(position->velocity_x.w.i - motion->tile_x) +
                            abs(position->velocity_y.w.i - motion->tile_y);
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
            position->x.w.i += (position->velocity_x.w.i * TILE_SIZE + TILE_CENTER_OFFSET - position->x.w.i) /
                               motion->travel_frames;
            position->y.w.i += (position->velocity_y.w.i * TILE_SIZE + TILE_CENTER_OFFSET - position->y.w.i) /
                               motion->travel_frames;
            position->z.w.i += (position->velocity_z.w.i - position->z.w.i) / motion->travel_frames;
        }
        if (motion->travel_frames <= 0) {
            meat.subtype = ITEM_MEAT;
            meat.kind = ITEM_KIND_GOODS;
            meat.amount = 0;
            meat.flags = 0;
            place_item_at_valid_floor_position(position->velocity_x.w.i, position->velocity_y.w.i,
                                               position->velocity_z.w.i, sprite->source, &meat);
            motion->owner->action_data.halves.low = WEADOG_THROW_COMPLETE;
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN)
            goto interpolate;
    }
fall:
    if (motion->phase == WEADOG_FLIGHT_SHRINK_AND_FALL) {
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        sprite->scale_x = sprite->scale_y -= 0xC8;
        fall_height = position->z.w.i;
        if (sample_terrain_surface_height(tile_origin(motion->tile_x), tile_origin(motion->tile_y),
                                          position->z.w.i - HEIGHT_STEP) -
                7 <
            fall_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->tile_x),
                                                            tile_origin(motion->tile_y),
                                                            position->z.w.i - HEIGHT_STEP);
            position->z.w.frac = 0;
            motion->owner->action_data.halves.low = WEADOG_THROW_COMPLETE;
            NODE_MARK_REMOVE(motion);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN)
            goto fall;
    }
    for (first_pass = 1; first_pass || (sprite->flags & SPRITE_OFFSCREEN); first_pass = 0) {
        if (motion->phase != WEADOG_FLIGHT_FLY)
            return;
        position->x.v += motion->velocity_x;
        motion->velocity_x += motion->acceleration_x;
        position->y.v += motion->velocity_y;
        motion->velocity_y += motion->acceleration_y;
        if (motion->tile_x + tile_steps[motion->direction].x == position->x.w.i / TILE_SIZE &&
            motion->tile_y + tile_steps[motion->direction].y == position->y.w.i / TILE_SIZE) {
            if (is_position_blocked_or_without_floor(position->x.w.i, position->y.w.i,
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
                motion->tile_x += tile_steps[motion->direction].x;
                motion->tile_y += tile_steps[motion->direction].y;
            }
            sprite->depth_bias = 0;
        }
        position->z.v += motion->velocity_z;
        motion->velocity_z += motion->gravity;
        move_height = position->z.w.i;
        if (sample_terrain_surface_height(tile_origin(motion->tile_x), tile_origin(motion->tile_y),
                                          position->z.w.i - HEIGHT_STEP) -
                16 <
            move_height) {
            position->z.w.i = sample_terrain_surface_height(tile_origin(motion->tile_x),
                                                            tile_origin(motion->tile_y),
                                                            position->z.w.i - HEIGHT_STEP);
            position->z.w.frac = 0;
            motion->acceleration_y = 0;
            motion->velocity_y = 0;
            motion->acceleration_x = 0;
            motion->velocity_x = 0;
            motion->phase++;
            if (find_valid_floor_item_position(motion->tile_x, motion->tile_y,
                                               position->z.w.i - HEIGHT_STEP,
                                               &position->velocity_x.w.i, &position->velocity_y.w.i,
                                               &position->velocity_z.w.i) != 0)
                return;
            motion->phase = WEADOG_FLIGHT_SHRINK_AND_FALL;
            motion->velocity_z = -0x80000;
            return;
        }
    }
}
