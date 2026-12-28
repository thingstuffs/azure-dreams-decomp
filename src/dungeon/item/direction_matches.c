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

/*
 * Tests the entry halfword against the direction selector: below two for 0, equal to two for 1, or
 * zero for 2; other selectors fail.
 */
static __inline__ u8 entry_kind_matches_route_kind(DungeonRoomEntry *room, u8 direction) {
    u8 match = 0;
    switch (direction) {
    case 0:
        match = room->kind < 2;
        break;
    case 1:
        match = room->kind == 2;
        break;
    case 2:
        match = room->kind == 0;
        break;
    }
    return match;
}

/* Select a different route point, store its coordinates and update the actor's facing. */
s32 select_actor_route_target(SpriteFrameState *sprite, s32 kind, ActorRecord *actor, u16 *out) {
    DungeonRoomEntry *s1;
    s16 s0;
    s16 i;
    s16 count;
    s16 entry_count;
    s16 mod;
    s8 type;
    s32 b72, b73;
    s32 match;
    u8 bitmap[8];

    if (sprite->room_index >= 0) {
        s16 angle;
        s16 d;
        s8 n;

        b72 = (u8)actor->creature.target_tile_x;
        b73 = (u8)actor->creature.target_tile_y;
        if (!(((b72 | b73) != 0) && (sprite->room_index == (s16)kind))) {
            actor->creature.target_tile_y = 0;
            actor->creature.target_tile_x = 0;
            actor->creature.route_entry_kind = 0;
            sprite->movement_index = 0xFF;
            s1 = get_active_room_entries(sprite->room_index);
            if (s1 != 0) {
                count = dungeon_rooms[sprite->room_index].entry_count;
                for (i = 0; i < count; i++) {
                    if (s1[i].x != 0 && abs(sprite->tile_x - s1[i].x) < 2 && abs(sprite->tile_y - s1[i].y) < 2) {
                        sprite->movement_index = i;
                        actor->creature.route_entry_kind = s1[i].kind;
                        break;
                    }
                }
                i = 0;
                s0 = generate_random_value();
                if (entry_count = dungeon_rooms[sprite->room_index].entry_count, type = sprite->room_index, entry_count > 0) {
                    do {
                        mod = s0 % dungeon_rooms[type].entry_count;
                        s0 = mod;
                        if (s1[mod].x != 0) {
                            if (sprite->movement_index != mod) {
                                match = entry_kind_matches_route_kind(&s1[mod], actor->creature.route_entry_kind);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        s0++;
                    } while (entry_count = dungeon_rooms[sprite->room_index].entry_count, type = sprite->room_index, i < entry_count);
                    return 0;
                }
            }
            return 0;
        }

        if ((sprite->tile_x == b72) && (sprite->tile_y == b73)) {
            s1 = get_active_room_entries(sprite->room_index);
            if (s1 != 0) {
                s0 = g_dungeon_status.turn_counter;
                if (entry_count = dungeon_rooms[sprite->room_index].entry_count, type = sprite->room_index, entry_count > 0) {
                    i = 0;
                    do {
                        mod = s0 % dungeon_rooms[type].entry_count;
                        s0 = mod;
                        if (s1[mod].x != 0) {
                            if (sprite->movement_index != mod) {
                                match = entry_kind_matches_route_kind(&s1[mod], actor->creature.route_entry_kind);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        s0++;
                    } while (entry_count = dungeon_rooms[sprite->room_index].entry_count, type = sprite->room_index, i < entry_count);
                }
            }
            return 0;
        }

        d = ((actor->creature.facing >> DIRECTION_SHIFT) - 4) & DIRECTION_MASK;
        /* BYTES: Clearing the eight flags by byte or by library call changes the compiled unit. */
        *(s32 *)&bitmap[0] = 0;
        /* BYTES: Clearing the eight flags by byte or by library call changes the compiled unit. */
        *(s32 *)&bitmap[4] = 0;
        bitmap[d] = 1;
        bitmap[(d + 1) & DIRECTION_MASK] = 1;
        bitmap[(d - 1) & DIRECTION_MASK] = 1;
        angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, actor->creature.target_tile_x, actor->creature.target_tile_y,
            out) & ANGLE_MASK;
        d = ((angle >> DIRECTION_SHIFT) - 4) & DIRECTION_MASK;
        bitmap[d] = 1;
        bitmap[(d + 1) & DIRECTION_MASK] = 1;
        bitmap[(d - 1) & DIRECTION_MASK] = 1;
        for (i = 0; i < DIRECTION_COUNT; i++) {
            if (*out & 2) {
                d = ((angle - actor_turn_angle_offsets[i]) >> DIRECTION_SHIFT) & DIRECTION_MASK;
                n = d;
            } else {
                d = ((angle + actor_turn_angle_offsets[i]) >> DIRECTION_SHIFT) & DIRECTION_MASK;
                n = d;
            }
            if (bitmap[n] == 0) {
                if (sample_terrain_surface_height(direction_x_offsets[n] + tile_origin(sprite->tile_x),
                    direction_y_offsets[n] + tile_origin(sprite->tile_y), actor->creature.ground_height - HEIGHT_STEP) < TERRAIN_NO_FLOOR) {
                    actor->creature.facing = d << DIRECTION_SHIFT;
                    return 0;
                }
            }
        }
        return 0;

L_BCB8:
        actor->creature.target_tile_x = s1[s0].x;
        actor->creature.target_tile_y = s1[s0].y;
        actor->creature.route_entry_kind = s1[s0].kind;
        actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, actor->creature.target_tile_x, actor->creature.target_tile_y, out);
        sprite->movement_index = s0;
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
