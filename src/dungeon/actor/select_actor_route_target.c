#include "sdk/libc.h"
#include "shared/dir_step.h"
/* Room waypoint selection and terrain-checked actor movement directions. */
#include "common.h"
#include "dungeon/level/direction_offsets.h"
#include "dungeon/system/random.h"
#include "dungeon/item.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item/position.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Route kind 0 accepts room entry kinds below two, 1 accepts only two and 2 accepts only zero. Other route kinds fail.
 */
static __inline__ u8 entry_kind_matches_route_kind(DungeonRoomEntry *entry, u8 route_entry_kind) {
    u8 match = 0;
    switch (route_entry_kind) {
    case 0:
        match = entry->kind < 2;
        break;
    case 1:
        match = entry->kind == 2;
        break;
    case 2:
        match = entry->kind == 0;
        break;
    }
    return match;
}

/* Keeps an actor on its room route: picks the next point when needed, else may turn the actor on its way; outside
 * rooms it only tries a turn. */
s32 select_actor_route_target(SpriteFrameState *sprite, s32 route_room, ActorRecord *actor, u16 *facing_flags) {
    DungeonRoomEntry *entries;
    s16 entry_index;
    s16 i;
    s16 count;
    s16 entry_count;
    s16 wrapped_index;
    s8 room_index;
    s32 target_x, target_y;
    s32 match;
    u8 excluded_dirs[DIRECTION_COUNT];

    if (sprite->room_index >= 0) {
        s16 angle;
        s16 direction;
        s8 candidate_dir;

        target_x = (u8)actor->creature.target_tile_x;
        target_y = (u8)actor->creature.target_tile_y;
        if ((target_x | target_y) == 0 || sprite->room_index != (s16)route_room) {
            actor->creature.target_tile_y = 0;
            actor->creature.target_tile_x = 0;
            actor->creature.route_entry_kind = 0;
            sprite->movement_index = 0xFF;
            entries = get_active_room_entries(sprite->room_index);
            if (entries != NULL) {
                count = dungeon_rooms[sprite->room_index].entry_count;
                for (i = 0; i < count; i++) {
                    if (entries[i].x != 0 && abs(sprite->tile_x - entries[i].x) < 2 &&
                        abs(sprite->tile_y - entries[i].y) < 2) {
                        sprite->movement_index = i;
                        actor->creature.route_entry_kind = entries[i].kind;
                        break;
                    }
                }
                i = 0;
                entry_index = generate_random_value();
                if (entry_count = dungeon_rooms[sprite->room_index].entry_count, room_index = sprite->room_index,
                    entry_count > 0) {
                    do {
                        wrapped_index = entry_index % dungeon_rooms[room_index].entry_count;
                        entry_index = wrapped_index;
                        if (entries[wrapped_index].x != 0) {
                            if (sprite->movement_index != wrapped_index) {
                                match = entry_kind_matches_route_kind(&entries[wrapped_index],
                                                                      actor->creature.route_entry_kind);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        entry_index++;
                    } while (entry_count = dungeon_rooms[sprite->room_index].entry_count,
                             room_index = sprite->room_index, i < entry_count);
                    return 0;
                }
            }
            return 0;
        }

        if ((sprite->tile_x == target_x) && (sprite->tile_y == target_y)) {
            entries = get_active_room_entries(sprite->room_index);
            if (entries != NULL) {
                entry_index = g_dungeon_status.turn_counter;
                if (entry_count = dungeon_rooms[sprite->room_index].entry_count, room_index = sprite->room_index,
                    entry_count > 0) {
                    i = 0;
                    do {
                        wrapped_index = entry_index % dungeon_rooms[room_index].entry_count;
                        entry_index = wrapped_index;
                        if (entries[wrapped_index].x != 0) {
                            if (sprite->movement_index != wrapped_index) {
                                match = entry_kind_matches_route_kind(&entries[wrapped_index],
                                                                      actor->creature.route_entry_kind);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        entry_index++;
                    } while (entry_count = dungeon_rooms[sprite->room_index].entry_count,
                             room_index = sprite->room_index, i < entry_count);
                }
            }
            return 0;
        }

        direction = ((actor->creature.facing >> DIRECTION_SHIFT) - DIRECTION_HALF_TURN) & DIRECTION_MASK;
        /* BYTES: Clearing the eight flags by byte or by library call changes the compiled unit. */
        *(s32 *)&excluded_dirs[0] = 0;
        /* BYTES: Clearing the eight flags by byte or by library call changes the compiled unit. */
        *(s32 *)&excluded_dirs[4] = 0;
        excluded_dirs[direction] = 1;
        excluded_dirs[(direction + 1) & DIRECTION_MASK] = 1;
        excluded_dirs[(direction - 1) & DIRECTION_MASK] = 1;
        angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, actor->creature.target_tile_x,
                                                     actor->creature.target_tile_y, facing_flags) &
                ANGLE_MASK;
        direction = ((angle >> DIRECTION_SHIFT) - DIRECTION_HALF_TURN) & DIRECTION_MASK;
        excluded_dirs[direction] = 1;
        excluded_dirs[(direction + 1) & DIRECTION_MASK] = 1;
        excluded_dirs[(direction - 1) & DIRECTION_MASK] = 1;
        for (i = 0; i < DIRECTION_COUNT; i++) {
            if (*facing_flags & ACTION_FACING_ROUNDED_UP) {
                direction = ((angle - actor_turn_angle_offsets[i]) >> DIRECTION_SHIFT) & DIRECTION_MASK;
                candidate_dir = direction;
            } else {
                direction = ((angle + actor_turn_angle_offsets[i]) >> DIRECTION_SHIFT) & DIRECTION_MASK;
                candidate_dir = direction;
            }
            if (excluded_dirs[candidate_dir] == 0) {
                if (sample_terrain_surface_height(direction_x_offsets[candidate_dir] + tile_origin(sprite->tile_x),
                                                  direction_y_offsets[candidate_dir] + tile_origin(sprite->tile_y),
                                                  actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR) {
                    actor->creature.facing = direction << DIRECTION_SHIFT;
                    return 0;
                }
            }
        }
        return 0;

L_BCB8:
        actor->creature.target_tile_x = entries[entry_index].x;
        actor->creature.target_tile_y = entries[entry_index].y;
        actor->creature.route_entry_kind = entries[entry_index].kind;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            sprite->tile_x, sprite->tile_y, actor->creature.target_tile_x, actor->creature.target_tile_y, facing_flags);
        sprite->movement_index = entry_index;
    } else {
        s32 dir;

        sprite->movement_index = 0xFF;
        dir = FACING_DIRECTION(actor->creature.facing - actor_turn_angle_offsets[1]);
        if (sample_terrain_surface_height(direction_x_offsets[dir] + tile_origin(sprite->tile_x),
                                          direction_y_offsets[dir] + tile_origin(sprite->tile_y),
                                          actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR) {
            actor->creature.facing = dir << DIRECTION_SHIFT;
        }
    }
    return 0;
}
