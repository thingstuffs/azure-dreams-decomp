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

/*
 * Tests the entry halfword against the direction selector: below two for 0, equal to two for 1, or
 * zero for 2; other selectors fail.
 */
static __inline__ u8 direction_matches(DungeonRoomEntry *entry, u8 direction) {
    u8 match = 0;
    switch (direction) {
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

/* Select a different route point, store its coordinates and update the actor's facing. */
s32 select_actor_route_target(SpriteFrameState *actor_held, s32 kind, ActorRecord *actor, u16 *out) {
    DungeonRoomEntry *s1;
    DungeonRoomEntry *scan_entry;
    DungeonRoomEntry *entry;
    s16 s0;
    s16 i;
    s16 count;
    s16 c3;
    s16 mod;
    u8 type;
    s32 b72, b73;
    s32 match;
    u8 bitmap[8];

    if (*(s8 *)((u8 *)actor_held + 0x26) >= 0) {
        b72 = (u8)actor->target_tile_x;
        b73 = (u8)actor->target_tile_y;
        if (!(((b72 | b73) != 0) && (*(s8 *)((u8 *)actor_held + 0x26) == (s16)kind))) {
            actor->target_tile_y = 0;
            actor->target_tile_x = 0;
            actor->unk_67 = 0;
            ((u8 *)actor_held)[0x27] = 0xFF;
            s1 = get_active_room_entries(*(s8 *)((u8 *)actor_held + 0x26));
            if (s1 != 0) {
                count = dungeon_rooms[(s8)((u8 *)actor_held)[0x26]].entry_count;
                for (i = 0; i < count; i++) {
                    scan_entry = (DungeonRoomEntry *)((unsigned long)(i * sizeof(DungeonRoomEntry)) + (unsigned long)s1);
                    if (scan_entry->x != 0 && abs(((u8 *)actor_held)[0x24] - scan_entry->x) < 2 && abs(((u8 *)actor_held)[0x25] - scan_entry->y) < 2) {
                        ((u8 *)actor_held)[0x27] = i;
                        actor->unk_67 = scan_entry->kind;
                        break;
                    }
                }
                i = 0;
                s0 = generate_random_value();
                if (c3 = dungeon_rooms[*(s8 *)((u8 *)actor_held + 0x26)].entry_count, type = ((u8 *)actor_held)[0x26], c3 > 0) {
                    do {
                        DungeonRoomEntry *cand_entry;
                        mod = s0 % dungeon_rooms[(s8)type].entry_count;
                        cand_entry = (DungeonRoomEntry *)((unsigned long)(mod * sizeof(DungeonRoomEntry)) + (unsigned long)s1);
                        s0 = mod;
                        if (cand_entry->x != 0) {
                            if (((u8 *)actor_held)[0x27] != (s16)mod) {
                                match = direction_matches(cand_entry, actor->unk_67);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        s0++;
                    } while (c3 = dungeon_rooms[*(s8 *)((u8 *)actor_held + 0x26)].entry_count, type = ((u8 *)actor_held)[0x26], i < c3);
                    return 0;
                }
            }
            return 0;
        }

        if ((((u8 *)actor_held)[0x24] == b72) && (((u8 *)actor_held)[0x25] == b73)) {
            s1 = get_active_room_entries(*(s8 *)((u8 *)actor_held + 0x26));
            if (s1 != 0) {
                s0 = g_dungeon_status.turn_counter;
                if (c3 = dungeon_rooms[*(s8 *)((u8 *)actor_held + 0x26)].entry_count, type = ((u8 *)actor_held)[0x26], c3 > 0) {
                    i = 0;
                    do {
                        mod = s0 % dungeon_rooms[(s8)type].entry_count;
                        entry = (DungeonRoomEntry *)((unsigned long)(mod * sizeof(DungeonRoomEntry)) + (unsigned long)s1);
                        s0 = mod;
                        if (entry->x != 0) {
                            if (((u8 *)actor_held)[0x27] != (s16)mod) {
                                match = direction_matches(entry, actor->unk_67);
                                if (match) {
                                    goto L_BCB8;
                                }
                            }
                        }
                        i++;
                        s0++;
                    } while (c3 = dungeon_rooms[*(s8 *)((u8 *)actor_held + 0x26)].entry_count, type = ((u8 *)actor_held)[0x26], i < c3);
                }
            }
            return 0;
        }

        {
            s16 angle;
            s16 d;
            s8 n;

            d = ((actor->facing >> 9) - 4) & 7;
            *(s32 *)&bitmap[0] = 0;
            *(s32 *)&bitmap[4] = 0;
            bitmap[d] = 1;
            bitmap[(d + 1) & 7] = 1;
            bitmap[(d - 1) & 7] = 1;
            angle = get_rounded_facing_and_rounding_flag(((u8 *)actor_held)[0x24], ((u8 *)actor_held)[0x25], actor->target_tile_x, actor->target_tile_y,
                out) & 0xFFF;
            d = ((angle >> 9) - 4) & 7;
            bitmap[d] = 1;
            bitmap[(d + 1) & 7] = 1;
            bitmap[(d - 1) & 7] = 1;
            for (i = 0; i < 8; i++) {
                if (*out & 2) {
                    d = ((angle - actor_turn_angle_offsets[i]) >> 9) & 7;
                    n = d;
                } else {
                    d = ((angle + actor_turn_angle_offsets[i]) >> 9) & 7;
                    n = d;
                }
                if (bitmap[n] == 0) {
                    if ((s16)sample_terrain_surface_height((u16)(direction_x_offsets[n] + (((u8 *)actor_held)[0x24] << 6)), (u16)(direction_y_offsets[n] + (((u8 *)actor_held)[0x25] << 6)), (u16)actor->ground_height - 0x20) < 0x200) {
                        actor->facing = d << 9;
                        return 0;
                    }
                }
            }
            return 0;
        }

L_BCB8:
        actor->target_tile_x = s1[s0].x;
        actor->target_tile_y = s1[s0].y;
        actor->unk_67 = s1[s0].kind;
        actor->facing = get_rounded_facing_and_rounding_flag(((u8 *)actor_held)[0x24], ((u8 *)actor_held)[0x25], actor->target_tile_x, actor->target_tile_y, out);
        ((u8 *)actor_held)[0x27] = s0;
    } else {
        s32 dir;

        ((u8 *)actor_held)[0x27] = 0xFF;
        dir = ((actor->facing - actor_turn_angle_offsets[1]) >> 9) & 7;
        if ((s16)sample_terrain_surface_height((u16)(direction_x_offsets[dir] + (((u8 *)actor_held)[0x24] << 6)), (u16)(direction_y_offsets[dir] + (((u8 *)actor_held)[0x25] << 6)),
                (u16)actor->ground_height - 0x20) < 0x200) {
            actor->facing = dir << 9;
        }
    }
    return 0;
}
