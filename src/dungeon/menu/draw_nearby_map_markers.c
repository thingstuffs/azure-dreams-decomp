#include "shared/monster_ids.h"
#include "dungeon/level/floor_flags.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/menu.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"

#include "dungeon/level/floor_object_positions.h"

extern s16 get_tile_chebyshev_distance(Rec_D_80082E80 *start_record, Rec_D_80082E80 *end_record);




/* Services pending redraw flags, then draws map markers for nearby monsters, dropped items, and large map entries. */
void draw_nearby_map_markers(void *ordering_table, InactiveTypeTwelveObjectBody *unused_object) {
    SpriteColor colour;
    ActorRecord *head;
    ActorRecord *entry;
    long playerAndIndex;
    SpriteFrameState *player;
    GameWork *system;
    DungeonItemPosition *mapEntry;
    DungeonFloorMarker *objectEntry;
    DungeonItemEntry *info;
    DungeonFloorObjectPosition *position;
    s32 brightness;
    SpriteColor *firstColour;
    void *firstContext;
    s32 distance;

    system = &g_game_work;
    head = dungeon_actor_ring_anchor;

    if (dungeon_floor_flags & 0x1000) {
        dungeon_floor_flags &= ~0x1000;
        redraw_map_cell_markers();
    }
    if (dungeon_floor_flags & FLOOR_REVEAL_MONSTERS) {
        dungeon_floor_flags &= ~FLOOR_REVEAL_MONSTERS;
        draw_monster_map_markers();
    }
    if (dungeon_floor_flags & FLOOR_REVEAL_ITEMS) {
        dungeon_floor_flags &= ~FLOOR_REVEAL_ITEMS;
        draw_item_map_markers();
    }
    if (dungeon_floor_flags & FLOOR_REVEAL_TRAPS) {
        dungeon_floor_flags &= ~FLOOR_REVEAL_TRAPS;
        draw_trap_map_markers();
    }
    if (dungeon_floor_flags & FLOOR_REVEAL_ELEVATOR) {
        dungeon_floor_flags &= ~FLOOR_REVEAL_ELEVATOR;
        draw_elevator_map_markers();
    }

    brightness = (rsin(system->frame_counter << 8) >> 6) + 0x80;
    firstColour = &colour;
    if (brightness >= 0x100) {
        brightness = 0xff;
    }
    firstContext = ordering_table;
    player = &reference_tile_object;
    colour.c.code = 0x68;
    colour.c.b = 0;
    colour.c.g = brightness;
    colour.c.r = brightness;
    append_map_dot_tile(player->tile_x, player->tile_y, firstColour, firstContext);

    entry = NODE_BODY(head->next_actor_header);
    colour.c.g = 0;
    if (entry != head) {
        for (; entry != head; entry = NODE_BODY(entry->next_actor_header)) {
            /* UNION: The initialized entryFlag local receives the flag tested for this map entry. */
            union { s32 value; } entryFlag = {0};
            /* UNION: The initialized entryType local holds the current entry type for both comparisons. */
            union { s32 value; } entryType = {0};
            /* UNION: The initialized markerKind local preserves the choice across the drawing call. */
            union { long value; } markerKind = {0};
            /* UNION: The initialized kind local accumulates the marker choice for this entry. */
            union { long value; } kind = {0};
            /* UNION: The initialized object local holds the sprite used for visibility and tile coordinates. */
            union { SpriteFrameState *value; } object = {0};
            if ((s8)entry->species > 0) {
                object.value = NODE_HEADER(entry)->sprite;
                if (!(dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE)) {
                    if (object.value->room_index < 0 ||
                        object.value->room_index != reference_tile_object.room_index) {
                        distance = get_tile_chebyshev_distance((Rec_D_80082E80 *)object.value,
                                                 (Rec_D_80082E80 *)&reference_tile_object);
                        if ((s16)distance >= 4) {
                            continue;
                        }
                    }
                }

                kind.value = 0;
                if ((entryType.value = entry->species) == MONSTER_MANOEVA) {
                    if ((entryFlag.value = (u8)entry->tail.scratch.common.unk_AC.parts.action_marker) != 0) {
                        kind.value = 2;
                    } else {
                        kind.value = 1;
                    }
                } else if ((entryType.value = entry->species) != MONSTER_STEALTH ||
                           ((s16 *)&entry->unk_A4.value)[1] == 0 ||
                           (dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE)) {
                    kind.value = 1;
                }

                markerKind.value = kind.value;
                if (markerKind.value != 0) {
                    if (markerKind.value == 2) {
                        colour.c.b = brightness;
                        colour.c.r = 0;
                    }
                    append_map_dot_tile(object.value->tile_x, object.value->tile_y, &colour, ordering_table);
                    if (markerKind.value == 2) {
                        colour.c.b = 0;
                        colour.c.r = brightness;
                    }
                }
            }
        }
    }
    playerAndIndex = 0;
    mapEntry = dungeon_ground_item_positions;
    info = dungeon_ground_items;
    colour.c.b = brightness;
    colour.c.r = 0;
    do {
        if (info[playerAndIndex].kind != 0) {
            if ((dungeon_floor_flags & FLOOR_ITEMS_VISIBLE) ||
                get_packed_tile_height(mapEntry[playerAndIndex].x,
                              mapEntry[playerAndIndex].y)) {
                append_map_dot_tile(mapEntry[playerAndIndex].x,
                              mapEntry[playerAndIndex].y, &colour, ordering_table);
            }
        }
        playerAndIndex++;
    } while (playerAndIndex < 0x40);

    playerAndIndex = 0;
    objectEntry = dungeon_floor_marker_entries;
    colour.c.b = 0;
    colour.c.g = brightness;
    for (; playerAndIndex < 4 && objectEntry[playerAndIndex].kind == 2; playerAndIndex++) {
        if ((dungeon_floor_flags & FLOOR_ELEVATOR_VISIBLE) ||
            get_packed_tile_height(objectEntry[playerAndIndex].x,
                          objectEntry[playerAndIndex].y)) {
            append_map_dot_tile((u16)objectEntry[playerAndIndex].x,
                          (u16)objectEntry[playerAndIndex].y, &colour, ordering_table);
        }
    }

    playerAndIndex = 0;
    position = dungeon_floor_object_positions;
    info = floor_objects;
    colour.c.g = 0x20;
    colour.c.b = brightness;
    colour.c.r = brightness;
    do {
        if (info[playerAndIndex].kind != 0 &&
            info[playerAndIndex].subtype != 0 &&
            !(info[playerAndIndex].flags & 0x40)) {
            if ((dungeon_floor_flags & FLOOR_TRAPS_VISIBLE) ||
                (!(info[playerAndIndex].flags & 0x80) &&
                 get_packed_tile_height(position[playerAndIndex].x,
                               position[playerAndIndex].y))) {
                append_map_dot_tile(position[playerAndIndex].x,
                              position[playerAndIndex].y, &colour, ordering_table);
            }
        }
        playerAndIndex++;
    } while (playerAndIndex < 0x20);
}
