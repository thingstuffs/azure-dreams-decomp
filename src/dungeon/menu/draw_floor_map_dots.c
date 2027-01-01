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
#include "sdk/libgte.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/level/floor_object_positions.h"
#include "shared/item_ids.h"

/* Draws the map dots for the player, monsters in sight, and known or revealed items, elevators and traps, after any
 * map redraw the floor flags ask for. */
void draw_floor_map_dots(u32 *ordering_table, MapViewportTransition *unused_object) {
    SpriteColor colour;
    ActorRecord *head;
    ActorRecord *entry;
    long index;
    SpriteFrameState *player;
    GameWork *system;
    DungeonItemPosition *item_positions;
    DungeonFloorMarker *floor_markers;
    DungeonItemEntry *ground_items;
    DungeonItemEntry *traps;
    DungeonFloorObjectPosition *trap_positions;
    s32 brightness;
    SpriteColor *firstColour;
    s32 distance;

    system = &g_game_work;
    head = &dungeon_player_actor->actor;

    if (dungeon_floor_flags & FLOOR_REDRAW_CELLS) {
        dungeon_floor_flags &= ~FLOOR_REDRAW_CELLS;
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
        brightness = COLOR_CHANNEL_MAX;
    }
    player = &reference_tile_object;
    colour.c.cd = GPU_TILE_1;
    colour.c.b = 0;
    colour.c.r = colour.c.g = brightness;
    append_map_dot_tile(player->tile_x, player->tile_y, firstColour, ordering_table);

    entry = NODE_BODY(head->creature.next_actor_header);
    colour.c.g = 0;
    if (entry != head) {
        for (; entry != head; entry = NODE_BODY(entry->creature.next_actor_header)) {
            /* UNION: The initialized manoeva_disguised local receives the flag tested for this map entry. */
            union { s32 value; } manoeva_disguised = {0};
            /* UNION: The initialized entryType local holds the current entry type for both comparisons. */
            union { s32 value; } entryType = {0};
            /* UNION: The initialized markerKind local preserves the choice across the drawing call. */
            union { long value; } markerKind = {0};
            /* UNION: The initialized kind local accumulates the marker choice for this entry. */
            union { long value; } kind = {0};
            /* UNION: The initialized monster_sprite local holds the sprite used for visibility and tile coordinates. */
            union { SpriteFrameState *value; } monster_sprite = {0};
            if ((s8)entry->creature.species > MONSTER_PLAYER) {
                monster_sprite.value = NODE_HEADER(entry)->sprite;
                if (!(dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE)) {
                    if (monster_sprite.value->room_index < 0 ||
                        monster_sprite.value->room_index != reference_tile_object.room_index) {
                        distance = get_tile_chebyshev_distance(monster_sprite.value,
                                                               &reference_tile_object);
                        if (distance >= 4) {
                            continue;
                        }
                    }
                }

                kind.value = 0;
                if ((entryType.value = entry->creature.species) == MONSTER_MANOEVA) {
                    if ((manoeva_disguised.value = entry->tail.scratch.manoeva.disguised) != 0) {
                        kind.value = 2;
                    } else {
                        kind.value = 1;
                    }
                } else if ((entryType.value = entry->creature.species) != MONSTER_STEALTH ||
                           entry->action_data.halves.high == STEALTH_VISIBLE ||
                           (dungeon_floor_flags & FLOOR_MONSTERS_VISIBLE)) {
                    kind.value = 1;
                }

                markerKind.value = kind.value;
                if (markerKind.value != 0) {
                    if (markerKind.value == 2) {
                        colour.c.b = brightness;
                        colour.c.r = 0;
                    }
                    append_map_dot_tile(monster_sprite.value->tile_x, monster_sprite.value->tile_y, &colour,
                                        ordering_table);
                    if (markerKind.value == 2) {
                        colour.c.b = 0;
                        colour.c.r = brightness;
                    }
                }
            }
        }
    }
    index = 0;
    item_positions = dungeon_ground_item_positions;
    ground_items = dungeon_ground_items;
    colour.c.b = brightness;
    colour.c.r = 0;
    do {
        if (ground_items[index].kind != ITEM_KIND_NONE) {
            if ((dungeon_floor_flags & FLOOR_ITEMS_VISIBLE) ||
                get_packed_tile_height(item_positions[index].x,
                                       item_positions[index].y)) {
                append_map_dot_tile(item_positions[index].x,
                                    item_positions[index].y, &colour, ordering_table);
            }
        }
        index++;
    } while (index < GROUND_ITEM_COUNT);

    index = 0;
    floor_markers = dungeon_floor_marker_entries;
    colour.c.b = 0;
    colour.c.g = brightness;
    for (; index < 4 && floor_markers[index].kind == FLOOR_MARKER_ELEVATOR; index++) {
        if ((dungeon_floor_flags & FLOOR_ELEVATOR_VISIBLE) ||
            get_packed_tile_height(floor_markers[index].x,
                                   floor_markers[index].y)) {
            append_map_dot_tile((u16)floor_markers[index].x,
                                (u16)floor_markers[index].y, &colour, ordering_table);
        }
    }

    index = 0;
    trap_positions = dungeon_floor_object_positions;
    traps = floor_objects;
    colour.c.g = 0x20;
    colour.c.r = colour.c.b = brightness;
    do {
        if (traps[index].kind != ITEM_KIND_NONE &&
            traps[index].subtype != 0 &&
            !(traps[index].flags & TRAP_STAYS_HIDDEN)) {
            if ((dungeon_floor_flags & FLOOR_TRAPS_VISIBLE) ||
                (!(traps[index].flags & TRAP_HIDDEN) &&
                 get_packed_tile_height(trap_positions[index].x,
                                        trap_positions[index].y))) {
                append_map_dot_tile(trap_positions[index].x,
                                    trap_positions[index].y, &colour, ordering_table);
            }
        }
        index++;
    } while (index < FLOOR_OBJECT_COUNT);
}
