/* Floor layout loading, random room and corridor generation, and special room placement. */
#include "dungeon/level/room_flags.h"
#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level/tile.h"
#include "engine/graphics.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/item/category.h"
#include "dungeon/item.h"
#include "dungeon/item/position.h"
#include "shared/monster_ids.h"
#include "shared/dungeon_floor.h"
#include "shared/game_state.h"
#include "dungeon/level/tile_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/level/floor_object_position_entry.h"
#include "dungeon/level/generate.h"
#include "engine/scene.h"
#include "engine/scene/command_words.h"
#include "shared/item_ids.h"
#include "dungeon/level/movement_limits.h"
#include "engine/cd_commands.h"
#include "shared/action_log_codes.h"
#include "shared/disc_layout.h"
#include "script_symbols.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "shared/dungeon_height_query.h"
#include "engine/runtime.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Clears all three halfwords in each of the 4,096 generation cells. */
void clear_generation_cell_grid(void) {
    DungeonGenerationCell *entry;
    s32 entries_left;

    entry = generation_cells;
    entries_left = 4096;
    while (entries_left > 0) {
        entries_left--;
        entry->kind = CELL_KIND_EMPTY;
        entry->flags = GENERATION_FREE;
        entry->height = 0;
        entry++;
    }
}

/* Keeps only the requested flag bits in each generation cell within the rectangle. */
void mask_generation_cell_rect(s16 start_x, s16 start_y, s16 rect_width, s16 rect_height, u16 mask) {
    s32 x;
    s32 y;
    MapGrid *config;
    DungeonGenerationCell *cells;

    config = &g_game_work.map;
    cells = generation_cells;
    for (y = start_y; y < start_y + rect_height; y++) {
        for (x = start_x; x < start_x + rect_width; x++) {
            cells[x + (y << config->shiftX)].flags &= mask;
        }
    }
}

/* Calls mask_generation_cell_rect with 0, 0, 64, 64, 0. */
void clear_generation_cell_masks(void) {
    mask_generation_cell_rect(0, 0, GENERATION_GRID_SIDE, GENERATION_GRID_SIDE, 0);
}

/* Clears the flags in each dungeon-room record. */
void clear_dungeon_room_flags(void) {
    DungeonRoom *entry;
    s32 remaining;

    entry = dungeon_rooms;
    for (remaining = DUNGEON_ROOM_CAPACITY; remaining > 0; remaining--) {
        entry->flags = 0;
        entry++;
    }
}

/* Returns the first nonzero generation mark in the rectangle, 0 if it is clear, or -1 if it touches or crosses the
 * map's edge. */
s16 find_first_nonzero_rectangle_field(s16 start_x, s16 start_y, s16 width, s16 height) {
    MapGrid *config;
    s32 row;
    s32 rows_left;

    row = start_y;
    if (row <= 0 || start_x <= 0) {
        return GEN_RECT_OUT_OF_BOUNDS;
    }
    config = &g_game_work.map;
    if (row + height >= (1 << config->shiftY) || start_x + width >= (1 << config->shiftX)) {
        return GEN_RECT_OUT_OF_BOUNDS;
    }
    rows_left = height;
    while (rows_left > 0) {
        s32 cols_left;
        s32 x;

        cols_left = width;
        x = start_x;
        while (cols_left > 0) {
            DungeonGenerationCell *cell;

            cell = &generation_cells[(row << config->shiftX) + x];
            if (cell->flags != GENERATION_FREE) {
                return cell->flags;
            }
            cols_left -= 1;
            x += 1;
        }
        rows_left -= 1;
        row += 1;
    }
    return GENERATION_FREE;
}

/* Writes the given mark into every generation cell in the rectangle. */
void fill_generation_cell_marks(s16 start_x, s16 y, s16 width, s32 height, u16 fill_value) {
    s16 rows_left;
    s32 span_left;
    s32 width_shifted;
    s32 start_x_shifted;
    s32 x;
    s32 row_y;
    MapGrid *grid_settings;

    rows_left = height;
    grid_settings = &g_game_work.map;
    if ((s16)height > 0) {
        width_shifted = width << 16;
        start_x_shifted = start_x << 16;
        do {
            span_left = width_shifted >> 16;
            x = start_x_shifted >> 16;
            if (span_left > 0) {
                row_y = y;
                do {
                    span_left--;
                    generation_cells[(row_y << grid_settings->shiftX) + x].flags = fill_value;
                    x++;
                } while (span_left > 0);
            }
            rows_left--;
            y++;
        } while (rows_left > 0);
    }
}

/* Packs active room records together, clears unused slots, and updates the room count. */
void compact_generation_regions(void) {
    DungeonRoom *read_entry;
    DungeonRoom *write_entry;
    s32 entry_count;
    s32 entry_index;

    entry_index = 0;
    entry_count = 0;
    read_entry = dungeon_rooms;
    write_entry = dungeon_rooms;
    while (entry_index < DUNGEON_ROOM_CAPACITY) {
        if (read_entry->active != ROOM_INACTIVE) {
            if (entry_index != entry_count) {
                *write_entry = *read_entry;
            }
            write_entry++;
            entry_count += 1;
        }
        entry_index += 1;
        read_entry++;
    }

    entry_index = entry_count;
    if (entry_count < DUNGEON_ROOM_CAPACITY) {
        do {
            dungeon_rooms[entry_index].active = ROOM_INACTIVE;
            dungeon_rooms[entry_index].entry_count = 0;
            dungeon_rooms[entry_index].entries = NULL;
        } while (++entry_index < DUNGEON_ROOM_CAPACITY);
    }
    dungeon_room_count = entry_count;
}

void clear_generation_region_entries(void) {
    s32 i;

    for (i = DUNGEON_LAST_ROOM_SLOT; i >= 0; i--) {
        dungeon_rooms[i].active = ROOM_INACTIVE;
        dungeon_rooms[i].entry_count = 0;
        dungeon_rooms[i].entries = NULL;
    }
}

/* Appends coordinates and a value to an active room's cell list. */
void append_generation_region_entry(s16 room_index, s16 x, s16 y, s16 kind) {
    s16 count;

    if (dungeon_rooms[room_index].active != ROOM_INACTIVE) {
        count = dungeon_rooms[room_index].entry_count;
        dungeon_rooms[room_index].entries = generation_region_cell_entries[room_index];
        dungeon_rooms[room_index].entry_count = count + 1;
        generation_region_cell_entries[room_index][count].kind = kind;
        generation_region_cell_entries[room_index][count].x = x;
        generation_region_cell_entries[room_index][count].y = y;
    }
}

/* Places up to four elevator markers on free spawn tiles and lowers their terrain by 32. */
void place_random_floor_elevators(void) {
    u8 x;
    u8 y;
    MapGrid *grid = &g_game_work.map;
    DungeonGenerationCell *cells = grid->cells;
    DungeonFloorMarker *markers;
    DungeonFloorMarker *marker;
    s32 marker_index;
    s32 slot_index;

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_SECOND_TOWER || current_dungeon_floor != DUNGEON_TOP_FLOOR) {
        for (marker_index = 0; marker_index < 4; marker_index++) {
retry:
            while ((s16)select_dungeon_spawn_tile(&x, &y) < 0) {
            }

            for (slot_index = 0; slot_index < GROUND_ITEM_COUNT; slot_index++) {
                if (dungeon_ground_items[slot_index].kind != ITEM_KIND_NONE &&
                    dungeon_ground_item_positions[slot_index].x == x &&
                    dungeon_ground_item_positions[slot_index].y == y) {
                    goto retry;
                }
            }
            for (slot_index = 0; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
                if (floor_objects[slot_index].kind != ITEM_KIND_NONE &&
                    dungeon_floor_object_positions[slot_index].x == x &&
                    dungeon_floor_object_positions[slot_index].y == y) {
                    goto retry;
                }
            }

            markers = dungeon_floor_marker_entries;
            marker = &markers[marker_index];
            marker->kind = FLOOR_MARKER_ELEVATOR;
            marker->x = x;
            marker->y = y;
            cells[x + (y << grid->shiftX)].height -= HEIGHT_STEP;
            marker->height = cells[x + (y << grid->shiftX)].height;
            cells[x + (y << grid->shiftX)].kind = CELL_KIND_ELEVATOR;
            set_tile_flags_or_count_occupant(x, y, TILE_HAS_OBJECT);
            if ((generate_random_value() & 0x3F) != 0) {
                break;
            }
        }

        for (marker_index++; marker_index < 4; marker_index++) {
            markers[marker_index].kind = FLOOR_MARKER_NONE;
        }
    }
}

/* Writes blocked border tiles around the generation grid. */
void init_grid_border_cells(void) {
    s32 edge_index;
    DungeonGenerationCell *cell;
    MapGrid *grid_config = &g_game_work.map;

    edge_index = 0;
    if ((1 << grid_config->shiftY) > 0) {
        s32 border_type = CELL_KIND_BLOCK;
        s32 border_height = CELL_HEIGHT_BORDER;
        s32 step = 1;

        do {
            cell = &generation_cells[edge_index << grid_config->shiftX];
            cell->kind = border_type;
            cell->height = border_height;
            cell->flags |= TILE_BLOCKED | TILE_SHOWS_NEIGHBOR_SIDES;

            cell = &generation_cells[((step + edge_index) << grid_config->shiftX) - 1];
            cell->kind = border_type;
            cell->height = border_height;
            cell->flags |= TILE_BLOCKED | TILE_SHOWS_NEIGHBOR_SIDES;
        } while (++edge_index < (step << grid_config->shiftY));
    }

    for (edge_index = 0; edge_index < (1 << grid_config->shiftY); edge_index++) {
        cell = &generation_cells[edge_index];
        cell->kind = CELL_KIND_BLOCK;
        cell->height = CELL_HEIGHT_BORDER;
        cell->flags |= TILE_BLOCKED | TILE_SHOWS_NEIGHBOR_SIDES;

        cell = &generation_cells[(((1 << grid_config->shiftY) - 1) << grid_config->shiftX) + edge_index - 1];
        cell->kind = CELL_KIND_BLOCK;
        cell->height = CELL_HEIGHT_BORDER;
        cell->flags |= TILE_BLOCKED | TILE_SHOWS_NEIGHBOR_SIDES;
    }
}

/* Sentinel for next_direction in check_room_connectivity. */
#define PATH_NO_DIRECTION (-1) /* No unvisited neighbor has been chosen yet */

/* Marks reachable room tiles, returning 0 when traversal cannot cover the eligible cells. */
s16 check_room_connectivity(s16 region_id) {
    MapGrid *map = &scene_geometry;
    DungeonGenerationCell *cells = map->cells;
    s16 x;
    s16 y;
    s16 height;
    s16 steps;
    s32 direction;
    s16 next_direction;
    s32 open_count;
    s32 cell;

    height = find_lowest_eligible_surface(region_id, &x, &y, ROOM_SAMPLE_ANY);
    if (height >= TERRAIN_NO_FLOOR) {
        return 0;
    }
    cell = x + (y << map->shiftX);
    cells[cell].flags |= GENERATION_VISITED;
    steps = count_unblocked_cells_in_generation_region(region_id);
    for (;;) {
        next_direction = PATH_NO_DIRECTION;
        open_count = 0;
        for (direction = 7; direction >= 0; direction--) {
            if (classify_directional_movement(x, y, height, direction) != PATH_BLOCKED) {
                cell = (x + dir_step_x[direction]) + ((y + dir_step_y[direction]) << map->shiftX);
                if (!(cells[cell].flags & GENERATION_VISITED)) {
                    cells[cell].flags |= GENERATION_SEEN;
                    next_direction = direction;
                }
                open_count++;
            }
        }
        if (open_count == 0) {
            return 0;
        }
        if (next_direction >= 0) {
            x += dir_step_x[next_direction];
            y += dir_step_y[next_direction];
            cell = x + (y << map->shiftX);
            cells[cell].flags |= GENERATION_VISITED;
            if (--steps <= 0) {
                break;
            }
            height = sample_terrain_surface_height(tile_center(x), tile_center(y), TERRAIN_FROM_TOP);
        } else {
            height = find_unvisited_frontier_cell_in_room(region_id, &x, &y, 1);
            if (height >= TERRAIN_NO_FLOOR) {
                return 0;
            }
            cell = x + (y << map->shiftX);
            cells[cell].flags |= GENERATION_VISITED;
            if (--steps <= 0) {
                break;
            }
        }
    }
    return 1;
}

/* Counts room cells that are neither blocked nor visited nor open to hovering actors only. */
s16 count_unblocked_cells_in_generation_region(s16 entry_index) {
    s16 count = 0;
    DungeonRoom *entry_base = dungeon_rooms;
    DungeonRoom *region = &entry_base[entry_index];
    MapGrid *map = &g_game_work.map;
    s16 height = region->h;
    s16 y = region->y;
    s16 rows_left = height;

    if (height > 0) {
        DungeonRoom *entry = region;

        while (rows_left > 0) {
            DungeonGenerationCell *cell = (DungeonGenerationCell *)map->cells + (y << map->shiftX) + entry->x;
            s16 cols_left = entry->w;

            while (cols_left > 0) {
                if (!(cell->flags & (TILE_BLOCKED | TILE_HOVER_ONLY | GENERATION_VISITED))) {
                    count++;
                }
                cell++;
                cols_left--;
            }
            y++;
            rows_left--;
        }
    }
    return count;
}

/* Initial best_height in find_lowest_eligible_surface. */
#define ROOM_SAMPLE_UNSET (-512) /* No eligible surface has improved the starting height yet */

/* Finds the lowest floor among a room's eligible tiles, stores that tile and returns its height, or 512 if none
 * qualifies. */
s16 find_lowest_eligible_surface(s16 rect_index, s16 *out_x, s16 *out_y, s16 check_flags) {
    s16 best_height;
    s16 rows_left;
    s16 cols_left;
    s16 tile_y;
    s16 tile_x;
    s16 surface_height;
    s32 row_index;
    u16 flags;
    s32 tile_center_y;
    DungeonGenerationCell *cells;
    MapGrid *map;

    best_height = ROOM_SAMPLE_UNSET;
    rows_left = dungeon_rooms[rect_index].h;
    tile_y = dungeon_rooms[rect_index].y;
    map = &g_game_work.map;
    cells = map->cells;
    if (rows_left > 0) {
        do {
            cols_left = dungeon_rooms[rect_index].w;
            tile_x = dungeon_rooms[rect_index].x;
            if (cols_left > 0) {
                row_index = tile_y;
                tile_center_y = tile_center(row_index);
                do {
                    flags = cells[tile_x + (row_index << map->shiftX)].flags;
                    if (!(flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) &&
                        ((check_flags == ROOM_SAMPLE_ANY) ||
                         ((flags & (GENERATION_VISITED | GENERATION_SEEN)) == GENERATION_SEEN))) {
                        surface_height = sample_terrain_surface_height(tile_center(tile_x), tile_center_y,
                                                                       TERRAIN_FROM_TOP);
                        if (surface_height < TERRAIN_NO_FLOOR) {
                            if (best_height < surface_height) {
                                *out_x = tile_x;
                                best_height = surface_height;
                                *out_y = tile_y;
                            }
                        }
                    }
                    cols_left--;
                    tile_x++;
                } while (cols_left > 0);
            }
            rows_left--;
            tile_y++;
        } while (rows_left > 0);
    }
    if (best_height == ROOM_SAMPLE_UNSET) {
        best_height = TERRAIN_NO_FLOOR;
    }
    return best_height;
}

/* Returns the first unvisited frontier tile's surface height and coordinates, or 512. */
s16 find_unvisited_frontier_cell_in_room(s16 record_id, s16 *out_x, s16 *out_y, s32 search_mode) {
    s16 rows_left;
    s16 cols_left;
    s16 y;
    s16 x;
    s16 surface_height;
    s32 row;
    u16 flags;
    s32 center_y;
    DungeonGenerationCell *cell;
    MapGrid *map;

    rows_left = dungeon_rooms[record_id].h;
    y = dungeon_rooms[record_id].y;
    map = &g_game_work.map;
    if (rows_left > 0) {
        do {
            row = y;
            x = dungeon_rooms[record_id].x;
            cols_left = dungeon_rooms[record_id].w;
            cell = (DungeonGenerationCell *)map->cells + (row << map->shiftX) + x;
            if (cols_left > 0) {
                center_y = tile_center(row);
                do {
                    flags = cell->flags;
                    if (!(flags & (TILE_BLOCKED | TILE_HOVER_ONLY))) {
                        if ((flags & (GENERATION_VISITED | GENERATION_SEEN)) == GENERATION_SEEN) {
                            surface_height = sample_terrain_surface_height(tile_center(x), center_y, TERRAIN_FROM_TOP);
                            if (surface_height < TERRAIN_NO_FLOOR) {
                                *out_x = x;
                                *out_y = y;
                                return surface_height;
                            }
                        }
                    }
                    x++;
                    cols_left--;
                    cell++;
                } while (cols_left > 0);
            }
            rows_left--;
            y++;
        } while (rows_left > 0);
    }
    return TERRAIN_NO_FLOOR;
}

/* Checks a step in one direction: returns 2 if the floor there is level or higher, 1 for a drop of up to 32 units, or
 * 0 if blocked or deeper. */
s16 classify_directional_movement(s16 input_x, s16 input_y, s32 current_height, s16 direction) {
    u16 tile_flags;
    s16 probe_height;
    s16 target_height;
    s16 next_x;
    s16 next_y;

    probe_height = current_height - HEIGHT_STEP;
    if (check_diagonal_side_height(direction & 0xFFFF, input_x, input_y, probe_height) == 0) {
        return PATH_BLOCKED;
    }

    if (get_offset_map_cell_value_and_flags(input_x, input_y, direction, &tile_flags) == CELL_KIND_EMPTY) {
        return PATH_BLOCKED;
    }

    next_x = input_x + dir_step_x[direction];
    next_y = input_y + dir_step_y[direction];
    if (tile_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
        return PATH_BLOCKED;
    }

    target_height = sample_terrain_surface_height(tile_center(next_x), tile_center(next_y),
                                                  probe_height);
    if (target_height < TERRAIN_NO_FLOOR) {
        if ((s16)current_height >= target_height) {
            return PATH_LEVEL_OR_UP;
        }
        if ((target_height - (s16)current_height) < HEIGHT_STEP_LIMIT) {
            return PATH_STEP_DOWN;
        }
    }
    return PATH_BLOCKED;
}

/* Byte counts skipped while parsing the packed fixed floor layout. */
enum LayoutRecordSize {
    LAYOUT_LIST_END_BYTES = 2, /* Step past the two-byte list terminator to the next section */
    LAYOUT_MARKER_BYTES = 4, /* Advance to the next packed floor marker after reading its position and kind */
    LAYOUT_PLACEMENT_BYTES = 6, /* Skip a complete-list marker occupying a full item or object record */
};

/* Loads a fixed floor's rooms, elevators, items, objects, and compressed terrain from CD. */
void load_dungeon_layout(s16 layout_number) {
    MapGrid *cfg;
    DungeonGenerationCell *map;
    DungeonItemPosition *placed_record;
    u8 *layout_cursor;
    FloorLayoutHeader *layout_data;
    FloorLayoutRoom *room;
    s32 entry_index;
    s16 layout_index;
    s32 x_or_marker;
    struct CdReadCommand *layout_descriptor;
    s32 ground_height;
    u16 marker_height;
    u16 shift_y;

    layout_index = layout_number - 1;
    layout_data = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = layout_data;
    layout_descriptor = floor_layout_resource_descriptors[layout_index];
    cfg = &g_game_work.map;
    map = cfg->cells;
    Control_CD(CdlReadN, layout_descriptor, NULL);
    drain_cd_command_queue();
    entry_index = 0;

    room = layout_data->rooms;
    cfg->shiftX = layout_data->shift_x;
    cfg->maskX = (1 << cfg->shiftX) - 1;
    shift_y = layout_data->shift_y;
    cfg->spanX = TILE_SIZE << cfg->shiftX;
    cfg->shiftY = shift_y;
    cfg->maskY = (1 << cfg->shiftY) - 1;
    cfg->spanY = TILE_SIZE << cfg->shiftY;

    while (room->w != 0) {
        dungeon_rooms[entry_index].active = ROOM_ORDINARY;
        dungeon_rooms[entry_index].x = room->x;
        dungeon_rooms[entry_index].y = room->y;
        dungeon_rooms[entry_index].w = room->w;
        dungeon_rooms[entry_index].h = room->h;
        dungeon_rooms[entry_index].entry_count = 0;
        layout_cursor = room->entries;
        room++;
        while (*layout_cursor != 0) {
            dungeon_rooms[entry_index].entries = generation_region_cell_entries[entry_index];
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].x = *layout_cursor++;
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].y = *layout_cursor++;
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].kind = *layout_cursor;
            layout_cursor += 2;
            dungeon_rooms[entry_index].entry_count++;
        }
        entry_index++;
        layout_cursor += LAYOUT_LIST_END_BYTES;
        room = (FloorLayoutRoom *)layout_cursor;
    }
    layout_cursor = room->entries;
    room++;
    dungeon_room_count = entry_index;
    entry_index = 0;
    while (*layout_cursor != 0) {
        dungeon_floor_marker_entries[entry_index].kind = layout_cursor[2] + FLOOR_MARKER_ELEVATOR;
        dungeon_floor_marker_entries[entry_index].x = layout_cursor[0];
        dungeon_floor_marker_entries[entry_index].y = layout_cursor[1];
        marker_height = map[layout_cursor[0] + (layout_cursor[1] << cfg->shiftX)].height - HEIGHT_STEP;
        map[layout_cursor[0] + (layout_cursor[1] << cfg->shiftX)].height = marker_height;
        dungeon_floor_marker_entries[entry_index].height = marker_height;
        if (dungeon_floor_marker_entries[entry_index].kind == FLOOR_MARKER_ELEVATOR) {
            map[layout_cursor[0] + (layout_cursor[1] << cfg->shiftX)].kind = CELL_KIND_ELEVATOR;
        }
        set_tile_flags_or_count_occupant(layout_cursor[0], layout_cursor[1], TILE_HAS_OBJECT);
        entry_index++;
        layout_cursor += LAYOUT_MARKER_BYTES;
    }
    if (try_add_second_tower_entry(entry_index) != 0) {
        entry_index++;
    }
    floor_layout_loaded = 1;
    entry_index++;
    while (entry_index < 4) {
        dungeon_floor_marker_entries[entry_index].kind = FLOOR_MARKER_NONE;
        entry_index++;
    }

    layout_cursor += LAYOUT_LIST_END_BYTES;
    entry_index = 0;
    while ((x_or_marker = *layout_cursor) != 0) {
        if (x_or_marker == FLOOR_LIST_COMPLETE) {
            floor_loaded_content_flags[0] |= FLOOR_ITEMS_COMPLETE;
            layout_cursor += LAYOUT_PLACEMENT_BYTES;
            break;
        }
        layout_cursor++;
        dungeon_ground_item_positions[entry_index].x = x_or_marker;
        dungeon_ground_item_positions[entry_index].y = *layout_cursor++;
        dungeon_ground_items[entry_index].subtype = *layout_cursor++;
        dungeon_ground_items[entry_index].kind = *layout_cursor++;
        dungeon_ground_items[entry_index].flags = *layout_cursor++;
        dungeon_ground_items[entry_index].amount = *layout_cursor++;
        dungeon_ground_item_positions[entry_index].sprite_source =
            get_item_sprite_source(&dungeon_ground_items[entry_index]);
        entry_index++;
    }
    while (entry_index < GROUND_ITEM_COUNT) {
        dungeon_ground_items[entry_index].kind = ITEM_KIND_NONE;
        dungeon_ground_items[entry_index].subtype = 0;
        entry_index++;
    }

    layout_cursor += LAYOUT_LIST_END_BYTES;
    entry_index = 0;
    while ((x_or_marker = *layout_cursor) != 0) {
        if (x_or_marker == FLOOR_LIST_COMPLETE) {
            floor_loaded_content_flags[0] |= FLOOR_OBJECTS_COMPLETE;
            layout_cursor += LAYOUT_PLACEMENT_BYTES;
            break;
        }
        layout_cursor++;
        dungeon_floor_object_positions[entry_index].x = x_or_marker;
        dungeon_floor_object_positions[entry_index].y = *layout_cursor++;
        floor_objects[entry_index].subtype = *layout_cursor++;
        floor_objects[entry_index].kind = *layout_cursor++;
        floor_objects[entry_index].flags = *layout_cursor++;
        floor_objects[entry_index].amount = *layout_cursor++;
        /* The fixed floors have one trap, whose picture is a part: the table word is its address. */
        dungeon_floor_object_positions[entry_index].sprite_source =
            floor_object_sprite_sources[floor_objects[entry_index].subtype].part;
        set_tile_flags_or_count_occupant(dungeon_floor_object_positions[entry_index].x,
                                         dungeon_floor_object_positions[entry_index].y,
                                         TILE_HAS_OBJECT);
        entry_index++;
    }

    layout_cursor += LAYOUT_LIST_END_BYTES;
    while (*layout_cursor != 0) {
        dungeon_floor_flags |= FLOOR_NO_SPAWNS;
        dungeon_floor_object_positions[entry_index].x = *layout_cursor++;
        dungeon_floor_object_positions[entry_index].y = *layout_cursor++;
        floor_objects[entry_index].subtype = *layout_cursor++;
        floor_objects[entry_index].kind = *layout_cursor++;
        floor_objects[entry_index].flags = *layout_cursor++;
        floor_objects[entry_index].amount = *layout_cursor++;
        entry_index++;
    }
    layout_cursor += LAYOUT_LIST_END_BYTES;
    while (entry_index < FLOOR_OBJECT_COUNT) {
        floor_objects[entry_index].kind = ITEM_KIND_NONE;
        floor_objects[entry_index].subtype = 0;
        entry_index++;
    }

    decompress_lz(layout_cursor, generation_cells);
    for (entry_index = 0; dungeon_ground_items[entry_index].kind != ITEM_KIND_NONE; entry_index++) {
        placed_record = &dungeon_ground_item_positions[entry_index];
        ground_height =
            get_tile_base_height_at_coordinates(tile_origin(placed_record->x), tile_origin(placed_record->y));
        placed_record->ground_height = ground_height;
        placed_record->height = ground_height;
    }
}

/* Range of descriptor indices and package mapping for generated terrain. */
enum FloorVariantLayout {
    FLOOR_VARIANT_PACKAGE_BASE = 3, /* Add the package offset to the wrapped descriptor index */
    FLOOR_VARIANT_COUNT = 24, /* Wrap the resource variant into the terrain descriptor table */
};

/* Size of the inline ActionLog.entries array in bytes. */
#define ACTION_LOG_ENTRIES_BYTES 0x2000 /* Clear the entire entry buffer when starting or reseeding a recording */

/* Seeds floor generation, loads a fixed or random layout, and places elevators and border tiles. */
void build_dungeon_floor(void) {
    GameWork *game_work;
    u16 log_flags;
    ActionLog *log;
    FloorTrackConfiguration *track;
    s32 seed_low;
    s32 track_no;
    struct CdReadCommand *variant_descriptor;
    s32 i;

    log = &GAME_STATE->log;
    log_flags = log->head.flags;
    game_work = &g_game_work;

    if (log_flags & LOG_RESTORE) {
        u32 seed_increment;
        u16 updated_log_flags;

        restore_dungeon_random_seed(log->head.seed);
        seed_increment = generate_random_value();
        log->head.repeat = 0;
        log->head.cursor = 0;
        log->head.write_index = 0;
        log->head.seed += seed_increment & 0xFFFF;
        floor_generation_state.seed = log->head.seed;
        updated_log_flags = log->head.flags;
        floor_generation_state.floor_number = GAME_STATE->dungeon_floor;
        updated_log_flags &= ~(LOG_RESTORE | LOG_PLAYBACK);
        log->head.flags = updated_log_flags;
        bind_view_triplet_source(&view_reference_entity);
        bzero(GAME_STATE->log.entries, ACTION_LOG_ENTRIES_BYTES);
    } else if (log_flags & LOG_PLAYBACK) {
        log->head.repeat = 0;
        log->head.cursor = 0;
        floor_generation_state.seed = log->head.seed;
        floor_generation_state.floor_number = GAME_STATE->dungeon_floor;
        bind_view_triplet_source(&view_reference_entity);
    } else {
        u32 hi;

        log->head.flags = 0;
        seed_low = rand();
        hi = rand();
        log->head.repeat = 0;
        log->head.write_index = 0;
        log->entries[0].action = 0;
        log->entries[0].payload = 0;
        log->head.seed = floor_generation_state.seed = (seed_low | (hi << 16)) ^ game_work->frame_counter;
        bind_view_triplet_source(&view_reference_entity);
        bzero(GAME_STATE->log.entries, ACTION_LOG_ENTRIES_BYTES);
    }

    srand(floor_generation_state.seed);
    restore_dungeon_random_seed(floor_generation_state.seed);
    store_random_nibble();
    runtime_dispatch_state.entry_flags = 0;
    floor_loaded_content_flags[0] = 0;
    clear_dungeon_object_entries();
    clear_dungeon_ground_items();

    for (i = 3; i >= 0; i--) {
        dungeon_floor_marker_entries[i].kind = FLOOR_MARKER_NONE;
    }

    if (GAME_STATE->dungeon_floor >= FLOOR_PROGRESS_LIMIT) {
        GAME_STATE->dungeon_floor = FLOOR_PROGRESS_MAX;
    }

    track_no = choose_floor_layout_and_load_encounters();
    if (track_no != FLOOR_TRACK_GENERATED) {
        FloorTrackConfiguration *tracks;

        track_no--;
        clear_dungeon_room_flags();
        tracks = floor_track_configuration_records;
        track = &tracks[track_no];
        create_circular_segment_object(track->package_index);
        file_load_com(floor_track_resource_descriptors[track->table_index]);
        runtime_load_packed_resource_chunks(track->resource_layout_id, floor_resource_buffer);
        clear_generation_cell_grid();
        clear_generation_region_entries();
        if (track->layout != 0) {
            load_dungeon_layout(track->layout);
        }
        if (track->callback_list_id == 0) {
            dungeon_floor_flags &= ~FLOOR_CAN_FLATTEN;
        } else {
            run_indexed_callback_list(track->callback_list_id - 1);
            dungeon_floor_flags &= ~FLOOR_CAN_FLATTEN;
        }
    } else {
        if (GAME_STATE->dungeon_mode_state != DUNGEON_MODE_SECOND_TOWER) {
            create_circular_segment_object(floor_resource_variant % FLOOR_VARIANT_COUNT + FLOOR_VARIANT_PACKAGE_BASE);
            variant_descriptor = floor_variant_resource_descriptors[floor_resource_variant % FLOOR_VARIANT_COUNT];
        } else {
            s32 random_remainder;

            random_remainder = generate_random_value() & 0xFFFF;
            random_remainder %= FLOOR_VARIANT_COUNT;
            create_circular_segment_object((s16)(random_remainder + FLOOR_VARIANT_PACKAGE_BASE));
            variant_descriptor = floor_variant_resource_descriptors[random_remainder];
        }

        file_load_com(variant_descriptor);
        dungeon_floor_flags |= FLOOR_CAN_FLATTEN;
        runtime_load_packed_resource_chunks(0x29, floor_resource_buffer);
        create_wrapped_texture_scroll(2);

        do {
            clear_generation_cell_grid();
            clear_generation_region_entries();
        } while (generate_floor_layout() != LAYOUT_ACCEPT || floor_generation_state.room_count == 0);
    }
    apply_tile_kind_flags_across_map();
    if (floor_layout_loaded == 0) {
        place_random_floor_elevators();
    }
    init_grid_border_cells();
}

enum {
    BELDO_BATTLE_MUSIC = -1,
    BELDO_BATTLE_STREAM = 0x29,
    FLOORS_PER_MUSIC_GROUP = 5,
    FLOOR_MUSIC_GROUPS = 8,
    DUNGEON_SOUND_SET = 1
};

/* Returns 1 if the requested stream was already current. */
static __inline__ s32 activate_floor_stream(s32 stream) {
    return load_sound_stream_into_alternate_buffer(stream, DUNGEON_SOUND_SET, FLOOR_STREAM_ACTIVATE);
}

/* Keep stream zero in reserve without switching away from the selected music. */
static __inline__ void preload_floor_stream_zero(void) {
    load_sound_stream_into_alternate_buffer(0, DUNGEON_SOUND_SET, FLOOR_STREAM_PRELOAD);
}

static __inline__ void play_floor_sequence(void) {
    SD_Call(AUDIO_PLAY_SEQUENCE);
    drain_audio_commands_and_service_channels();
}

static __inline__ s32 cap_initial_spawn_level(s32 level) {
    if (level > ACTOR_LEVEL_MAX) {
        return ACTOR_LEVEL_MAX;
    }
    return level;
}

/* Number of floor_species_pool entries carried forward in the Second Tower. */
#define SPECIES_POOL_HALF_COUNT 16 /* Move the newer half of the egg species pool into the older half */

/* Monster entry counts and offsets in prepare_second_tower_spawns. */
enum SpawnGroupLayout {
    SPAWN_GROUP_SIZE = 4, /* Fill a group with the same species and level and start the next group after it */
    SPAWN_HALF_COUNT = 8, /* Begin the third group here and carry this many spawn entries forward on the next floor */
    SPAWN_FINAL_GROUP_OFFSET = 12, /* Start the last group of monster entries and corresponding egg pairs */
};

static __inline__ void prepare_second_tower_spawns(void) {
    s32 species;
    s32 level;
    s32 i;

    /* Each group fills four monster slots and eight egg slots. Only floor one needs a new first half. */
    if (floor_generation_state.floor_number == 1) {
        species = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
        level = floor_generation_state.floor_number + (generate_random_value() & 1);
        level = cap_initial_spawn_level(level);
        /* BYTES: One helper for this loop and the three below gives the same entries but other code. */
        for (i = 0; i < SPAWN_GROUP_SIZE; i++) {
            g_dungeon_status.monster_spawn_table[i].species = species;
            g_dungeon_status.monster_spawn_table[i].level = level;
            floor_species_pool[i * 2] = floor_species_pool[i * 2 + 1] = species;
        }

        species = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
        level = floor_generation_state.floor_number + (generate_random_value() & 1);
        level = cap_initial_spawn_level(level);
        for (i = 0; i < SPAWN_GROUP_SIZE; i++) {
            g_dungeon_status.monster_spawn_table[i + SPAWN_GROUP_SIZE].species = species;
            g_dungeon_status.monster_spawn_table[i + SPAWN_GROUP_SIZE].level = level;
            floor_species_pool[(i + SPAWN_GROUP_SIZE) * 2] = floor_species_pool[(i + SPAWN_GROUP_SIZE) * 2 + 1] =
                species;
        }
    } else {
        /* Keep the previous floor's last two groups. */
        __builtin_memcpy(g_dungeon_status.monster_spawn_table, g_dungeon_status.monster_spawn_table + SPAWN_HALF_COUNT,
                         SPAWN_HALF_COUNT * sizeof(FloorMonsterSpawn));
        __builtin_memcpy(floor_species_pool, floor_species_pool + SPECIES_POOL_HALF_COUNT,
                         SPECIES_POOL_HALF_COUNT * sizeof(floor_species_pool[0]));
    }

    /* BUG: The two new groups lack the cap of 99. On floor 99 a roll of 100 can leave
     * spawn_floor_monster_from_table looping forever. Capping both levels would prevent it. */
    species = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
    level = floor_generation_state.floor_number + (generate_random_value() & 1);
    for (i = 0; i < SPAWN_GROUP_SIZE; i++) {
        g_dungeon_status.monster_spawn_table[i + SPAWN_HALF_COUNT].species = species;
        g_dungeon_status.monster_spawn_table[i + SPAWN_HALF_COUNT].level = level;
        floor_species_pool[(i + SPAWN_HALF_COUNT) * 2] = floor_species_pool[(i + SPAWN_HALF_COUNT) * 2 + 1] = species;
    }

    species = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
    level = floor_generation_state.floor_number + (generate_random_value() & 1);
    for (i = 0; i < SPAWN_GROUP_SIZE; i++) {
        g_dungeon_status.monster_spawn_table[i + SPAWN_FINAL_GROUP_OFFSET].species = species;
        g_dungeon_status.monster_spawn_table[i + SPAWN_FINAL_GROUP_OFFSET].level = level;
        floor_species_pool[(i + SPAWN_FINAL_GROUP_OFFSET) * 2] =
            floor_species_pool[(i + SPAWN_FINAL_GROUP_OFFSET) * 2 + 1] = species;
    }
}

/* Level stored in the floor object reserved for Beldo. */
#define BELDO_ENCOUNTER_LEVEL 99 /* Give the scripted Beldo encounter its starting level */

/* Choose the layout track for build_dungeon_floor and prepare the music and encounters. */
s32 choose_floor_layout_and_load_encounters(void) {
    s32 layout_track = FLOOR_TRACK_GENERATED;
    s32 skip_spawn_tables = 0;
    s32 music_group;
    s32 stream_already_current;

    /* The guided visit lasts only through the first floor of the first run. */
    if (GAME_STATE->tower_entry_count == 1) {
        if (current_dungeon_floor < TOWER_SECOND_FLOOR) {
            GAME_STATE->dungeon_mode_state = DUNGEON_MODE_FIRST_VISIT;
            mark_carried_kewne_as_first_visit();
        } else if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
            GAME_STATE->dungeon_mode_state = DUNGEON_MODE_STORY;
        }
    }

    /* Demo floors skip encounter setup but still save the floor number. */
    switch (current_scene) {
    case SCENE_DEMO_FLOOR_1:
    case SCENE_DEMO_FLOOR_2:
    case SCENE_DEMO_FLOOR_3:
    case SCENE_DEMO_FLOOR_4:
        layout_track = FLOOR_TRACK_GENERATED;
        break;
    default:
        if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) {
            music_group = current_dungeon_floor / FLOORS_PER_MUSIC_GROUP;
            if (current_dungeon_floor >= DUNGEON_TOP_FLOOR) {
                skip_spawn_tables = 1;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            }

            if (current_dungeon_floor == DUNGEON_TOP_FLOOR) {
                layout_track = FLOOR_TRACK_SUMMIT;
                if (test_resident_bit(F_end_ending) != 0) {
                    music_group = FLOOR_MUSIC_GROUPS - 1;
                } else {
                    music_group = BELDO_BATTLE_MUSIC;
                    hold_active_actor_for_scene();
                }
                /* BYTES: Without this assignment the result is the same but the code differs. */
                skip_spawn_tables = 1;
            } else if (current_dungeon_floor < TOWER_SECOND_FLOOR) {
                layout_track = FLOOR_TRACK_FIRST_FLOOR_BASE + (generate_random_value() & 3);
            } else if (current_dungeon_floor == TOWER_SECOND_FLOOR && GAME_STATE->tower_entry_count != 1) {
                layout_track = FLOOR_TRACK_SECOND_FLOOR;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            } else if (current_dungeon_floor == BELDO_ENCOUNTER_FLOOR &&
                       test_resident_bit(F_veldil_dungeon_deatta) == 0) {
                /* Reserve slot zero for Beldo on an otherwise generated floor. */
                dungeon_floor_object_positions[0].x = 1;
                dungeon_floor_object_positions[0].y = 1;
                floor_objects[0].subtype = MONSTER_BELDO;
                floor_objects[0].kind = ITEM_KIND_FAMILIAR;
                floor_objects[0].flags = 0;
                floor_objects[0].amount = BELDO_ENCOUNTER_LEVEL;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            }

            /* A new stream overrides the hold on story music. */
            if (music_group >= 0) {
                stream_already_current = activate_floor_stream(music_group + 1);
                if (stream_already_current == SOUND_STREAM_PROCESSED) {
                    scene_music_hold = SCENE_MUSIC_FREE;
                }
                if (scene_music_hold == SCENE_MUSIC_FREE) {
                    fade_sequence_and_wait_until_idle();
                    scene_music_hold = SCENE_MUSIC_HOLD;
                    play_floor_sequence();
                }
                if (stream_already_current == SOUND_STREAM_PROCESSED) {
                    preload_floor_stream_zero();
                }
            } else {
                preload_floor_stream_zero();
                activate_floor_stream(BELDO_BATTLE_STREAM);
                play_floor_sequence();
                load_and_upload_sprite_resource(MONSTER_BELDO_LARGE);
            }

            /* The disc tables also supply the terrain variant, even on floors with no random spawns. */
            if (skip_spawn_tables == 0) {
                load_floor_spawn_tables(current_dungeon_floor);
            }
        } else if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
            layout_track = FLOOR_TRACK_FIRST_VISIT;
            dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            activate_floor_stream(1);
            play_floor_sequence();
            preload_floor_stream_zero();
        } else if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_SECOND_TOWER) {
            /* The Second Tower picks its music independently of the floor number. */
            music_group = generate_random_value() & (FLOOR_MUSIC_GROUPS - 1);
            stream_already_current = activate_floor_stream(music_group + 1);
            if (stream_already_current == SOUND_STREAM_PROCESSED) {
                fade_sequence_and_wait_until_idle();
                play_floor_sequence();
                preload_floor_stream_zero();
            }

            prepare_second_tower_spawns();
        }
    }

    GAME_STATE->dungeon_floor = current_dungeon_floor;
    return layout_track;
}

/* Number of bytes copied into monster_spawn_table by load_floor_spawn_tables. */
#define SPAWN_TABLE_BYTES 0x20 /* Copy the full table of monster species and level pairs */

/* Loads the floor's monster spawn tables and terrain resource variant from CD. */
void load_floor_spawn_tables(s16 resource_index) {
    CdReadCommand request;

    pack_tagged_resource_descriptor(1, &dungeon_resource_buffer, &request, resource_index + DISC_FLOOR_MONSTERS);
    Control_CD(CdlReadN, &request, NULL);
    drain_cd_command_queue();
    __builtin_memcpy(g_dungeon_status.monster_spawn_table, dungeon_resource_buffer.spawn_tables.spawn_table,
                     SPAWN_TABLE_BYTES);
    __builtin_memcpy(floor_species_pool, dungeon_resource_buffer.spawn_tables.species_pool, FLOOR_SPECIES_POOL_SIZE);
    floor_resource_variant = dungeon_resource_buffer.spawn_tables.generation_track_variant;
}

/* The familiar Kewne in the first familiar slot becomes the guide of the first visit. */
void mark_carried_kewne_as_first_visit(void) {
    s8 index = GAME_STATE->carry.familiar_items[COLLAR_SLOT_RED];
    DungeonItemEntry *item;

    if (index >= 0) {
        item = &GAME_STATE->carry.items[index];
        if (item->subtype == MONSTER_KEWNE) {
            item->subtype = MONSTER_KEWNE_FIRST_VISIT;
        }
    }
}

/* Return early for the current stream. Otherwise prepare the other buffer and load the sound set as needed.
 * Activation selects its markers. Preloading restores the previous buffer index. */
s32 load_sound_stream_into_alternate_buffer(s16 object_index, s16 sound_set_index, s16 activate) {
    s32 activate_tail_test;
    u16 saved_buffer_index = 0;
    s16 activate_tail = activate;
    s32 object_offset = object_index << 16;
    CdReadCommand **objects = sound_stream_resource_entries;
    CdReadCommand **slot =
        &objects[object_offset >> 16];
    CdReadCommand **buffers = sound_stream_buffer_entries;
    s16 buffer_index;
    CdReadCommand *requested_object;
    CdReadCommand *header_object;
    CdReadCommand *load_object;
    u32 header;
    u32 activation_or_address_or_header;
    if (*slot == buffers[sound_stream_buffer_index]) {
        return SOUND_STREAM_CURRENT;
    }

    if (load_dungeon_sound_effect_bank(FLOOR_EFFECT_BANK) != FLOOR_BANK_CURRENT) {
        audio_load_sound_effect_bank(FLOOR_EFFECT_BANK_EXTRA);
    }
    activation_or_address_or_header = activate << 16;
    if (activation_or_address_or_header == FLOOR_STREAM_PRELOAD) {
        saved_buffer_index = sound_stream_buffer_index;
    }

    buffer_index = sound_stream_buffer_index;
    requested_object = *slot;
    buffer_index ^= 1;
    sound_stream_buffer_index = buffer_index;
    if (requested_object != buffers[buffer_index]) {
        s32 shifted_index;
        CdReadCommand **reload_objects;
        s16 cd_command;

        if (loaded_sound_set_index != sound_set_index) {
            fade_sequence_and_wait_until_idle();
        }

        header_object = *slot;
        header_object->sectors_and_destination &= CD_READ_SECTOR_MASK;
        load_object = *slot;
        header = load_object->sectors_and_destination;
        if (sound_stream_buffer_index != 0) {
            activation_or_address_or_header = (u32)&sound_stream_secondary_marker_address & CD_READ_ADDRESS_MASK;
        } else {
            activation_or_address_or_header = (u32)&sound_stream_primary_marker_address & CD_READ_ADDRESS_MASK;
        }
        header |= activation_or_address_or_header;
        activation_or_address_or_header = header;
        cd_command = CdlReadN;
        shifted_index = object_index << 16;
        load_object->sectors_and_destination = activation_or_address_or_header;
        reload_objects = sound_stream_resource_entries;
        Control_CD(cd_command, reload_objects[shifted_index >> 16], NULL);
        sound_stream_buffer_entries[sound_stream_buffer_index] = reload_objects[shifted_index >> 16];
        drain_cd_command_queue();
    }

    load_sound_set(sound_set_index);
    activate_tail_test =
        activate_tail << 16;
    if (activate_tail_test != FLOOR_STREAM_PRELOAD) {
        s32 sound_command = AUDIO_SELECT_PRIMARY_MARKERS;
        if (sound_stream_buffer_index != 0) {
            sound_command = AUDIO_SELECT_SECONDARY_MARKERS;
        }
        SD_Call(sound_command);
        return SOUND_STREAM_PROCESSED;
    }

    sound_stream_buffer_index = saved_buffer_index;
    return SOUND_STREAM_PROCESSED;
}

/* Load the dungeon sound-effect bank (header and body reads) when its slot is stale, then wait for its channel. */
s16 load_dungeon_sound_effect_bank(s16 resource_index) {
    s16 slot_index;
    s32 resource_id;
    u8 *loaded_id;
    SoundEffectBankDescriptor *resource;
    CdReadCommand *header_read;

    resource = &sound_effect_bank_descriptors[resource_index];
    slot_index = resource->bank_slot - 1;
    loaded_id = &sound_effect_loaded_record_ids[slot_index];
    resource_id = resource_index + 1;
    if (*loaded_id == resource_id) {
        return FLOOR_BANK_CURRENT;
    }
    SD_Call(AUDIO_STOP_EFFECTS);
    drain_audio_commands_and_service_channels();
    *loaded_id = resource_index + 1;
    DrawSync(GPU_SYNC_WAIT);
    VSync(VSYNC_WAIT_NEXT);
    header_read = resource->header_read;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    Control_CD(CdlReadN, header_read, NULL);
    Control_CD(CdlReadN, resource->body_read, NULL);
    drain_cd_command_queue();
    set_sound_payload_slot(gpu_scratch_buffer_base);
    SD_Call(((AUDIO_FIRST_EFFECT_BANK_BIT << slot_index) | AUDIO_LOAD_BANK_GROUP) & 0xFFFF);
    drain_audio_commands_and_service_channels();
    do {
    } while (is_sound_bank_loaded(resource->bank_slot) != 1);
    return FLOOR_BANK_RELOADED;
}

/* In story mode on floor 2, after the ending and with the Second Tower key, adds its marker at tile (8, 8). */
s32 try_add_second_tower_entry(s16 entry_index) {
    DungeonFloorMarker *entry;
    DungeonFloorMarker *entries;

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) {
        if (current_dungeon_floor == TOWER_SECOND_FLOOR) {
            if (test_resident_bit(F_end_ending) != 0) {
                if (count_carried_items(ITEM_KIND_GOODS, ITEM_SECOND_TOWER_KEY) != 0) {
                    entries = dungeon_floor_marker_entries;
                    entry = entries;
                    entry += entry_index;
                    entry->kind = FLOOR_MARKER_SECOND_TOWER;
                    entry->x = 8;
                    entry->y = 8;
                    entry->height = 0;
                    set_tile_flags_or_count_occupant(8, 8, TILE_HAS_OBJECT);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Marks active_actor as held until the scene with Beldo starts. */
void hold_active_actor_for_scene(void) {
    g_dungeon_status.active_actor = ACTIVE_ACTOR_HELD_FOR_SCENE;
}

/* Assigns the given value to inactive cells inside the 64-by-64 generation grid. */
void fill_inactive_interior_cells(s16 value) {
    MapGrid *map;
    DungeonGenerationCell *cells;
    s32 row;
    s32 column;

    map = &g_game_work.map;
    cells = generation_cells;
    for (row = 1; row < DUNGEON_INTERIOR_END; row++) {
        for (column = 1; column < DUNGEON_INTERIOR_END; column++) {
            if (cells[column + (row << map->shiftX)].kind == CELL_KIND_EMPTY) {
                cells[column + (row << map->shiftX)].height = value;
            }
        }
    }
}

#define PLACE_EMPTY_ROOM_CELL(map, room, col, row) { \
    s32 sx; \
    s32 sy; \
    sx = (col) * (GENERATION_GRID_SIDE / generation_room_columns) + (generate_random_value() & 7) + 6; \
    sy = (row) * (GENERATION_GRID_SIDE / generation_room_rows) + (generate_random_value() & 7); \
    sy += 6; \
    dungeon_rooms[room].x = sx; \
    dungeon_rooms[room].y = sy; \
    generation_cells[((s16) sy << (map)->shiftX) + (s16) sx].height = generate_random_value() & ROOM_BASE_HEIGHT_MASK; \
}

/* Number of sides and byte stride of each packed side_exits entry. */
#define ROOM_SIDE_COUNT 4 /* Use one exit byte per side and try all sides before changing rooms */

/* Initial exit allowances in side_exits for a newly placed room. */
#define ROOM_EXITS_INITIAL 0x01010101 /* Allow one exit on each of the four sides */

/* Possible lengths of either room grid axis in generate_floor_layout. */
enum RoomGridExtent {
    ROOM_GRID_MIN_AXIS = 2, /* Use the shortest grid axis on the rarest roll */
    ROOM_GRID_MIDDLE_AXIS = 3, /* Use an intermediate grid axis on the other short-grid roll */
    ROOM_GRID_MAX_AXIS = 4, /* Use the full grid extent on ordinary rolls */
};

/* Capacity of slot_marks and side_exits in generate_floor_layout. */
#define ROOM_GRID_CAPACITY 16 /* Reserve a slot for each cell of the largest room grid */

/* Builds random rooms and connecting corridors, returning 1 when a corridor requires a retry. */
s16 generate_floor_layout(void) {
    s8 slot_marks[ROOM_GRID_CAPACITY];
    u32 side_exits[ROOM_GRID_CAPACITY]; /* four bytes per room, the exits left on each side */
    s16 to_dir;
    s16 ox;
    s16 oy;
    s32 tries;
    DungeonFloorGenerationState *state;
    u8 *exit_slot;
    u8 *sides;
    int full_height;
    s32 room_count_or_slot;
    s32 i;
    s32 k;
    s32 from_room;
    s32 grid_slots;
    s32 slot_count;
    s32 next_room;
    s32 side_base;
    s32 rnd;
    s32 direction;
    u8 *exits;
    MapGrid *grid;
    DungeonRoom *rooms;
    s32 from_dir;
    s32 start_x;
    s16 *link_count;
    DungeonRoomLink *links;
    s32 start_y;
    s32 padded_width;
    s32 padded_height;

    grid = &g_game_work.map;
    room_count_or_slot = 0;
    tries = 1024;
    rnd = generate_random_value();
    if ((rnd & 0x7F) == 0) {
        generation_room_columns = ROOM_GRID_MIN_AXIS;
    } else if ((rnd & 0x1F) == 0) {
        generation_room_columns = ROOM_GRID_MIDDLE_AXIS;
    } else {
        generation_room_columns = ROOM_GRID_MAX_AXIS;
    }
    rnd = generate_random_value();
    if ((rnd & 0x7F) == 0) {
        generation_room_rows = ROOM_GRID_MIN_AXIS;
    } else if ((rnd & 0x1F) == 0) {
        generation_room_rows = ROOM_GRID_MIDDLE_AXIS;
    } else {
        generation_room_rows = ROOM_GRID_MAX_AXIS;
    }
    for (i = 32; i > 0; i--) {
        links = &generation_room_link_pairs[i];
        links->to_room = 0;
        links->from_room = 0;
    }

    link_count = generation_room_link_count;
    *link_count = 0;
    if (((s16)random_dungeon_range_16(0, 512)) < 2) {
        room_count_or_slot = 1;
    } else {
        oy = (generation_room_rows * generation_room_columns) - 1;
        k = 0;
        while (oy >= 0) {
            slot_marks[k] = (generate_random_value() & 3) != 0;
            oy--;
            side_exits[k] = 0;
            k++;
        }

        for (oy = 0; oy < generation_room_rows; oy++) {
            for (ox = 0; ox < generation_room_columns; ox++) {
                k = (oy * generation_room_columns) + ox;
                if (slot_marks[k] > 0) {
                    s16 rx;
                    s16 ry;
                    s16 width;
                    s16 height;

                    rx = random_dungeon_range_16(0, (((GENERATION_GRID_SIDE / generation_room_columns) / 2) - 1) &
                                                        0xFFFF) +
                         (ox * (GENERATION_GRID_SIDE / generation_room_columns));
                    ry =
                        random_dungeon_range_16(0, (((GENERATION_GRID_SIDE / generation_room_rows) / 2) - 1) & 0xFFFF) +
                        (oy * (GENERATION_GRID_SIDE / generation_room_rows));
                    width = random_dungeon_range_16(0, (((GENERATION_GRID_SIDE / generation_room_columns) / 2) - 1) &
                                                           0xFFFF);
                    height =
                        random_dungeon_range_16(0, (((GENERATION_GRID_SIDE / generation_room_rows) / 2) - 1) & 0xFFFF) +
                        5;
                    if (height < 5) {
                        height = 5;
                    }
                    start_x = (s16)(rx - 2);
                    start_y = (s16)(ry - 2);
                    padded_width = (s16)(width + 9);
                    padded_height = (s16)(height + 4);
                    if (find_first_nonzero_rectangle_field(start_x, start_y, padded_width, padded_height) ==
                        GENERATION_FREE) {
                        dungeon_rooms[k].active = ROOM_ORDINARY;
                        fill_generation_cell_marks(start_x, start_y, padded_width, padded_height, k + 1);
                        dungeon_rooms[k].x = rx + 1;
                        dungeon_rooms[k].y = ry + 1;
                        dungeon_rooms[k].w = width + 3;
                        dungeon_rooms[k].h = height - 2;
                        dungeon_rooms[k].base_height = generate_random_value() & ROOM_BASE_HEIGHT_MASK;
                        room_count_or_slot++;
                        slot_marks[k] = ROOM_LINK_BUDGET;
                        side_exits[k] += ROOM_EXITS_INITIAL;
                    } else {
                        slot_marks[k] = ROOM_LINK_EMPTY;
                        PLACE_EMPTY_ROOM_CELL(grid, k, ox, oy);
                    }
                } else {
                    PLACE_EMPTY_ROOM_CELL(grid, k, ox, oy);
                }
            }
        }
    }

    clear_dungeon_room_flags();
    state = &floor_generation_state;
    state->room_count = room_count_or_slot;
    if ((s16)room_count_or_slot < 2) {
        state->room_count = 1;
        dungeon_rooms[0].x = 2;
        dungeon_rooms[0].y = 2;
        full_height = 1 << grid->shiftY;
        dungeon_rooms[0].active = ROOM_ORDINARY;
        dungeon_rooms[0].w = (1 << grid->shiftX) - 4;
        dungeon_rooms[0].h = full_height - 4;
        dungeon_rooms[0].base_height = generate_random_value() & ROOM_BASE_HEIGHT_MASK;
        generate_room_until_connected(&dungeon_rooms[0], 0);
    } else {
        for (oy = 0; oy < generation_room_rows; oy++) {
            for (ox = 0; ox < generation_room_columns; ox++) {
                k = (oy * generation_room_columns) + ox;
                if (dungeon_rooms[k].active != ROOM_INACTIVE) {
                    generate_room_until_connected(&dungeon_rooms[k], k);
                }
            }
        }

        fill_inactive_interior_cells(CELL_HEIGHT_FILLED);
        k = (generate_random_value() & 0xFFFF) % (generation_room_rows * generation_room_columns);
        direction = generate_random_value() & CORRIDOR_DIRECTION_MASK;
        rooms = dungeon_rooms;
        while (1) {
            grid_slots = generation_room_rows * generation_room_columns;
            if (grid_slots <= 0) {
                break;
            }
            i = 0;
            do {
                if (slot_marks[k] <= ROOM_LINK_EMPTY || rooms[k].active == ROOM_INACTIVE) {
                    k++;
                    k %= grid_slots;
                    i++;
                } else {
                    break;
                }
            } while (i < grid_slots);
            if (i >= (generation_room_rows * generation_room_columns)) {
                break;
            }
            i = ROOM_SIDE_COUNT;
            oy = k / generation_room_columns;
            ox = k % generation_room_columns;
            next_room = k;
            side_base = k * ROOM_SIDE_COUNT;
            exits = (u8 *)side_exits;
            sides = exits + side_base;
            from_room = (s16)k;
            do {
                from_dir = (s16)direction;
                exit_slot = &sides[(u32)(direction << 16) >> 17];
                if (*exit_slot != 0) {
                    to_dir = direction;
                    reset_generation_link_scratch();
                    next_room = search_outward_for_eligible_tile(&to_dir, ox, oy, slot_marks, exits, 1, from_room);
                    if (next_room >= 0) {
                        u8 *other_sides;
                        s32 link_index;
                        if (connect_rooms_with_corridor(from_dir, to_dir, from_room, next_room, slot_marks) !=
                            LAYOUT_ACCEPT) {
                            return LAYOUT_RETRY;
                        }
                        other_sides = &exits[next_room * ROOM_SIDE_COUNT];
                        (*exit_slot)--;
                        other_sides[((to_dir + DIRECTION_HALF_TURN) & DIRECTION_MASK) >> 1]--;
                        link_count = generation_room_link_count;
                        link_index = *link_count;
                        rooms[k].flags = ROOM_LINKED;
                        rooms[next_room].flags = ROOM_LINKED;
                        links = generation_room_link_pairs;
                        /* BYTES: The loop runs once; without it the compiler hands out other registers. */
                        do {
                            links[link_index].from_room = k;
                        } while (0);
                        links[*link_count].to_room = next_room;
                        (*link_count)++;
                        break;
                    }
                }
                i--;
                direction = (direction + DIRECTION_QUARTER_TURN) & CORRIDOR_DIRECTION_MASK;
            } while (i > 0);
            if (i <= 0) {
                grid_slots = generation_room_rows * generation_room_columns;
                room_count_or_slot = (k + 1) % grid_slots;
                for (i = 0; i < grid_slots; i++) {
                    if ((rooms[room_count_or_slot].flags != 0) && (slot_marks[room_count_or_slot] > ROOM_LINK_EMPTY)) {
                        break;
                    }
                    room_count_or_slot++;
                    room_count_or_slot = room_count_or_slot % grid_slots;
                }

                next_room = room_count_or_slot;
            } else {
                direction = ((u16)to_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
                slot_marks[k]--;
                if (slot_marks[k] <= 0) {
                    slot_marks[k] = ROOM_LINK_EXHAUSTED;
                }
            }
            k = next_room;
            tries--;
            if (tries < 0) {
                i = (generation_room_rows * generation_room_columns) - 1;
                for (; i >= 0; i--) {
                    if ((rooms[i].flags == 0) && (rooms[i].active != ROOM_INACTIVE)) {
                        clear_region_grid_rectangle(&rooms[i]);
                    }
                }
                break;
            }
        }
        generation_unflagged_room_count = 0;

        slot_count = generation_room_rows * generation_room_columns;
        for (i = 0; i < slot_count; i++) {
            if ((dungeon_rooms[i].flags == 0) && (dungeon_rooms[i].active != ROOM_INACTIVE)) {
                generation_unflagged_room_count++;
            }
        }
    }
    compact_generation_regions();
    clear_generation_cell_masks();
    checker_floor_tiles_in_rooms();
    return LAYOUT_ACCEPT;
}

/*
 * Clears four blocked-direction marks, resets the forward limit to the room-column count, and
 * clears both side-mark rows.
 */
void reset_generation_link_scratch(void) {
    s32 entry_index;

    generation_blocked_direction_marks[0] = generation_blocked_direction_marks[1] =
        generation_blocked_direction_marks[2] = generation_blocked_direction_marks[3] = 0;
    generation_search_forward_limit = generation_room_columns;

    for (entry_index = generation_room_columns - 1; entry_index >= 0; entry_index--) {
        s8 *entry = &generation_search_side_marks_alias[entry_index];

        entry[0] = 0;
        entry[LINK_SEARCH_SIDE_STRIDE] = 0;
    }
}

/* Failure sentinel returned by search_outward_for_eligible_tile. */
#define ROOM_SEARCH_FAILED (-1) /* Stop searching when no eligible destination room can be reached */

/* C89 default promotions keep the public final argument a word while this
 * definition gives the filter its original signed-halfword view. */
/* Search outward for a slot with links left and no direct link to the source room. Track blocked paths
 * and update the facing on a side turn. Return the slot index or -1. */
s16 search_outward_for_eligible_tile(facing, origin_x, origin_y, tiles, exits, radius, filter_arg)
s16 *facing;
s32 origin_x, origin_y;
s8 *tiles;
u8 *exits;
s32 radius;
s16 filter_arg;
{
    u16 start_x;
    u16 start_y;
    u16 saved_radius;
    u16 saved_from_room;
    s32 forward_limit;
    s32 search_radius;
    s32 facing_high;
    s32 facing_offset;
    u16 room_slot;
    s32 x;
    s32 y;
    s32 failures;
    s16 room_index;
    s8 room_mark;
    s32 forward_steps;
    s32 sides_left;
    s32 side;
    s32 side_steps;
    s32 turn_dir;
    s32 forward_dir;
    s32 forward_index;
    s32 turn_index;
    u16 next_x;
    u16 next_y;
    short *x_steps_base;
    short *y_steps_base;
    s8 *blocked;
    s8 *map_base;
    s8 *side_marks;

    facing_high = (u16)*facing << 16;
    facing_offset = facing_high >> 15;
    start_x = origin_x;
    start_y = origin_y;
    saved_radius = radius;
    failures = 0;
    x = origin_x + (u16)dir_step_x[facing_offset >> 1] * radius;
    y = origin_y + (u16)dir_step_y[facing_offset >> 1] * radius;

    saved_from_room = filter_arg;

    if (((s16)x >= 0) && ((s16)x < generation_room_columns) && ((s16)y >= 0) &&
        ((s16)y < generation_room_rows) && (generation_blocked_direction_marks[facing_high >> 17] == 0)) {
        room_slot = x + (s16)y * generation_room_columns;
        room_index = room_slot;
        room_mark = tiles[room_index];
        if (room_mark > ROOM_LINK_EMPTY) {
            if (has_generation_link_within_pair(room_index, filter_arg) == 0) {
                return room_index;
            }
            failures = 1;
        } else if (room_mark < ROOM_LINK_EMPTY) {
            failures = 1;
        }
    } else {
        failures++;
    }

    if (failures != 0) {
        generation_blocked_direction_marks[((u16)*facing << 16) >> 17] = 1;
        if ((s16)saved_radius < (s8)generation_search_forward_limit) {
            generation_search_forward_limit = saved_radius;
        }
    }

    if ((s16)saved_radius > (s8)generation_search_forward_limit) {
        forward_limit = (s8)generation_search_forward_limit;
    } else {
        forward_limit = (s16)saved_radius;
    }

    forward_steps = 1;
    if (forward_steps < (s16)saved_radius) {
        search_radius = (s16)saved_radius;
        do {
            sides_left = 2;
            if (forward_steps >= forward_limit) {
                failures++;
            } else {
                side_steps = search_radius - forward_steps;
                side = generate_random_value() & 1;
                x_steps_base = dir_step_x;
                y_steps_base = dir_step_y;
                for (; sides_left > 0; sides_left--, side ^= 1) {
                    forward_dir = *facing;
                    forward_index = forward_dir;
                    turn_dir = (forward_dir + generation_search_turn_offsets[side]) & CORRIDOR_DIRECTION_MASK;
                    turn_index = turn_dir;
                    next_x = start_x + x_steps_base[forward_index] * forward_steps +
                             x_steps_base[turn_index] * side_steps;
                    next_y = start_y + y_steps_base[forward_index] * forward_steps +
                             y_steps_base[turn_index] * side_steps;
                    if (((s16)next_x >= 0) && ((s16)next_x < generation_room_columns) &&
                        ((s16)next_y >= 0) && ((s16)next_y < generation_room_rows)) {
                        map_base = generation_search_side_marks_alias;
                        side_marks = map_base + side * LINK_SEARCH_SIDE_STRIDE;
                        blocked = side_marks + forward_steps;
                        if (*blocked == 0) {
                            room_slot = next_x + (s16)next_y * generation_room_columns;
                            room_index = room_slot;
                            map_base = tiles;
                            room_mark = map_base[room_index];
                            if (room_mark == ROOM_LINK_EMPTY) {
                                continue;
                            }
                            if (room_mark > ROOM_LINK_EMPTY) {
                                if (has_generation_link_within_pair(room_index, saved_from_room) == 0) {
                                    *facing = turn_dir;
                                    return room_index;
                                }
                            }
                            *blocked = 1;
                        }
                    }
                    failures++;
                }
            }
            forward_steps++;
        } while (forward_steps < search_radius);
    }

    if (failures < 3) {
        return search_outward_for_eligible_tile(facing, (s16)start_x, (s16)start_y, tiles, exits,
                                                (s16)(saved_radius + 1), (s16)saved_from_room);
    }
    return ROOM_SEARCH_FAILED;
}

/* Reports whether the two room indices already appear together in the generation link list. */
s32 has_generation_link_within_pair(s16 room_a, s16 room_b) {
    s32 pair_index;
    s32 first;
    s32 second;
    DungeonRoomLink *pairs;
    DungeonRoomLink *pair;
    u8 room;

    pair_index = generation_room_link_count[0] - 1;
    if (pair_index >= 0) {
        first = room_a;
        second = room_b;
        pairs = generation_room_link_pairs;
        pair = pairs + pair_index;
        do {
            room = pair->from_room;
            if (((room == first) || (room == second)) &&
                (((room = pair->to_room) == first) || (room == second))) {
                return 1;
            }
            pair_index--;
            pair--;
        } while (pair_index >= 0);
    }

    return 0;
}

/* Connects two rooms with a two-cell-wide corridor, returning 1 when the height changes cannot fit. */
s16 connect_rooms_with_corridor(s16 src_dir, s16 dest_dir, s16 src_idx, s16 dest_idx, s8 *room_marks) {
    CorridorEndpoint start;
    CorridorEndpoint end;
    CorridorEndpoint side_start;
    s16 src_offset_x;
    s16 src_offset_y;
    s16 dest_offset_x;
    s16 dest_offset_y;
    s16 bend_x;
    s16 bend_y;
    Fixed1616 main_height[1];
    s32 height_step[1];
    Fixed1616 side_height[1];
    s32 dest_x;
    s32 dest_y;
    s16 inward_dir;
    DungeonRoom *src_room;
    s16 path_length;
    s16 saved_dir;
    DungeonRoom *dest_room;
    MapGrid *dungeon;
    DungeonGenerationCell *edge_cell;
    DungeonGenerationCell *inner_cell;
    s16 travel_dir;
    s16 dest_out_dir;
    s16 room_idx;
    s16 dest_grid_x;
    s16 dest_grid_y;
    s32 src_x;
    s32 src_y;
    s32 cursor_x;
    s32 cursor_y;
    s32 src_height;
    s32 dest_height;
    s32 height_delta;
    s32 height_gap;

    dungeon = &g_game_work.map;
    src_room = &dungeon_rooms[src_idx];
    dest_room = &dungeon_rooms[dest_idx];
    path_length = 0;
    pick_relative_room_edge_point(src_dir, &src_offset_x, &src_offset_y, src_room);
    pick_relative_room_edge_point((dest_dir + DIRECTION_HALF_TURN) & CORRIDOR_DIRECTION_MASK, &dest_offset_x,
                                  &dest_offset_y, dest_room);
    travel_dir = src_dir;
    saved_dir = src_dir;
    if (dungeon_rooms[src_idx].active) {
        append_generation_region_entry(src_idx, src_room->x + src_offset_x, src_room->y + src_offset_y, 0);
    }
    if (dungeon_rooms[dest_idx].active) {
        append_generation_region_entry(dest_idx, dest_room->x + dest_offset_x, dest_room->y + dest_offset_y, 0);
    }
    save_or_restore_random_seed(RNG_SAVE_SEED);
    start.x = src_room->x + src_offset_x;
    start.y = src_room->y + src_offset_y;
    start.dir = src_dir;
    if (dungeon_rooms[src_idx].active) {
        start.x += dir_step_x[travel_dir];
        start.y += dir_step_y[travel_dir];
    }
    cursor_x = (s16)(src_idx % generation_room_columns) + dir_step_x[travel_dir];
    cursor_y = (s16)(src_idx / generation_room_columns) + dir_step_y[travel_dir];
    dest_grid_x = dest_idx % generation_room_columns;
    dest_grid_y = dest_idx / generation_room_columns;
    for (;;) {
        if (cursor_x == dest_grid_x && cursor_y == dest_grid_y) {
            if (dungeon_rooms[dest_idx].active) {
                end.x = dest_room->x + dest_offset_x;
                end.y = dest_room->y + dest_offset_y;
            } else {
                end.x = dest_room->x;
                end.y = dest_room->y;
            }
            end.x -= dir_step_x[dest_dir];
            end.y -= dir_step_y[dest_dir];
            path_length += carve_corridor_and_count_steps(&start, &end, CORRIDOR_ROLL_BEND, &bend_x, &bend_y);
            start.x += dir_step_x[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            start.y += dir_step_y[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            end.x += dir_step_x[(dest_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            end.y += dir_step_y[(dest_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            bend_x -= dir_step_x[travel_dir];
            bend_y -= dir_step_y[travel_dir];
            carve_corridor_and_count_steps(&start, &end, CORRIDOR_REUSE_BEND, &bend_x, &bend_y);
            break;
        }
        room_idx = cursor_y * generation_room_columns + cursor_x;
        room_marks[room_idx] = ROOM_LINK_BUDGET;
        end.x = dungeon_rooms[room_idx].x;
        end.y = dungeon_rooms[room_idx].y;
        path_length += carve_corridor_and_count_steps(&start, &end, CORRIDOR_ROLL_BEND, &bend_x, &bend_y);
        side_start = start;
        side_start.x += dir_step_x[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        side_start.y += dir_step_y[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        bend_x -= dir_step_x[travel_dir];
        bend_y -= dir_step_y[travel_dir];
        carve_corridor_and_count_steps(&side_start, &end, CORRIDOR_REUSE_BEND, &bend_x, &bend_y);
        start.x = end.x;
        start.y = end.y;
        if (dir_step_x[travel_dir] != 0) {
            if (cursor_x == dest_grid_x) {
                start.dir =
                    ((u32)compute_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) &
                    CORRIDOR_DIRECTION_MASK;
            }
        } else {
            if (cursor_y == dest_grid_y) {
                start.dir =
                    ((u32)compute_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) &
                    CORRIDOR_DIRECTION_MASK;
            }
        }
        cursor_x += dir_step_x[start.dir];
        cursor_y += dir_step_y[start.dir];
        travel_dir = start.dir;
    }

    travel_dir = saved_dir;
    inward_dir = (travel_dir + DIRECTION_HALF_TURN) & DIRECTION_MASK;
    src_x = src_room->x + src_offset_x;
    src_y = src_room->y + src_offset_y;
    edge_cell = &generation_cells[(src_y << dungeon->shiftX) + src_x];
    inner_cell =
        &generation_cells[((src_y + dir_step_y[inward_dir]) << dungeon->shiftX) + src_x + dir_step_x[inward_dir]];
    dest_x = dest_room->x + dest_offset_x;
    dest_y = dest_room->y + dest_offset_y;
    if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
        edge_cell->kind = (inner_cell->flags >> 1) + (travel_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
        edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
            edge_cell->height += PILLAR_BASE_DEPTH;
        }
    }
    if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
    } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        inner_cell->height += PILLAR_BASE_DEPTH;
    }

    cursor_x = src_x + dir_step_x[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
    cursor_y = src_y + dir_step_y[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
    edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
    inner_cell =
        &generation_cells[((cursor_y + dir_step_y[inward_dir]) << dungeon->shiftX) + cursor_x + dir_step_x[inward_dir]];
    if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
        edge_cell->kind = (inner_cell->flags >> 1) + (travel_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
        edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
            edge_cell->height += PILLAR_BASE_DEPTH;
        }
    }
    if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
    } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        inner_cell->height += PILLAR_BASE_DEPTH;
    }

    if (dungeon_rooms[dest_idx].active) {
        inward_dir = dest_dir;
        cursor_x = dest_x;
        cursor_y = dest_y;
        edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        cursor_x += dir_step_x[dest_dir];
        cursor_y += dir_step_y[dest_dir];
        inner_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        dest_out_dir = (dest_dir + DIRECTION_HALF_TURN) & CORRIDOR_DIRECTION_MASK;
        if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
            edge_cell->kind =
                (inner_cell->flags >> 1) + (dest_out_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
            edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
            if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
                edge_cell->height += PILLAR_BASE_DEPTH;
            }
        }
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
            inner_cell->kind = inner_cell->flags + (dest_out_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
            inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
            inner_cell->height += PILLAR_BASE_DEPTH;
        }

        cursor_x = dest_x + dir_step_x[(dest_out_dir - DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        cursor_y = dest_y + dir_step_y[(dest_out_dir - DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        inner_cell = &generation_cells[((cursor_y + dir_step_y[inward_dir]) << dungeon->shiftX) + cursor_x +
                                       dir_step_x[inward_dir]];
        if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
            edge_cell->kind =
                (inner_cell->flags >> 1) + (dest_out_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
            edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
            if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
                edge_cell->height += PILLAR_BASE_DEPTH;
            }
        }
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
            inner_cell->kind = inner_cell->flags + (dest_out_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_PILLAR, CELL_KIND_PILLAR_LAST)) {
            inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
            inner_cell->height += PILLAR_BASE_DEPTH;
        }
    }

    save_or_restore_random_seed(RNG_RESTORE_SEED);
    travel_dir = saved_dir;
    if (dungeon_rooms[src_idx].active) {
        src_height =
            generation_cells[((src_room->y + src_offset_y) << dungeon->shiftX) + src_room->x + src_offset_x].height;
    } else {
        src_height = generation_cells[(src_room->y << dungeon->shiftX) + src_room->x].height;
    }
    if (dungeon_rooms[dest_idx].active) {
        dest_height =
            generation_cells[((dest_room->y + dest_offset_y) << dungeon->shiftX) + dest_room->x + dest_offset_x].height;
    } else {
        dest_height = generation_cells[(dest_room->y << dungeon->shiftX) + dest_room->x].height;
    }
    if (path_length == 0) {
        path_length = 1;
    }
    height_delta = dest_height - src_height;
    height_gap = __builtin_abs(height_delta);
    if ((height_gap + 31) / FLOOR_STEP_HEIGHT > path_length) {
failed:
        return LAYOUT_RETRY;
    }
    height_step[0] = (height_gap << 16) / path_length;
    if (dest_height < src_height) {
        height_step[0] = -height_step[0];
    }
    main_height[0].v = side_height[0].v = src_height << 16;

    start.x = src_room->x + src_offset_x;
    start.y = src_room->y + src_offset_y;
    start.dir = travel_dir;
    if (dungeon_rooms[src_idx].active) {
        start.x += dir_step_x[travel_dir];
        start.y += dir_step_y[travel_dir];
    }
    cursor_x = (s16)(src_idx % generation_room_columns) + dir_step_x[travel_dir];
    cursor_y = (s16)(src_idx / generation_room_columns) + dir_step_y[travel_dir];
    dest_grid_x = dest_idx % generation_room_columns;
    dest_grid_y = dest_idx / generation_room_columns;
    for (;;) {
        if (cursor_x == dest_grid_x && cursor_y == dest_grid_y) {
            if (dungeon_rooms[dest_idx].active) {
                end.x = dest_room->x + dest_offset_x;
                end.y = dest_room->y + dest_offset_y;
            } else {
                end.x = dest_room->x;
                end.y = dest_room->y;
            }
            end.x -= dir_step_x[dest_dir];
            end.y -= dir_step_y[dest_dir];
            if (carve_corridor_toward_destination(&start, &end, CORRIDOR_ROLL_BEND, &bend_x, &bend_y, main_height,
                                                  height_step) < 0) {
                return LAYOUT_RETRY;
            }
            start.x += dir_step_x[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            start.y += dir_step_y[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            end.x += dir_step_x[(dest_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            end.y += dir_step_y[(dest_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
            bend_x -= dir_step_x[travel_dir];
            bend_y -= dir_step_y[travel_dir];
            if (carve_corridor_toward_destination(&start, &end, CORRIDOR_REUSE_BEND, &bend_x, &bend_y, side_height,
                                                  height_step) < 0) {
                goto failed;
            }
            break;
        }
        room_idx = cursor_y * generation_room_columns + cursor_x;
        room_marks[room_idx] = ROOM_LINK_BUDGET;
        end.x = dungeon_rooms[room_idx].x;
        end.y = dungeon_rooms[room_idx].y;
        if (carve_corridor_toward_destination(&start, &end, CORRIDOR_ROLL_BEND, &bend_x, &bend_y, main_height,
                                              height_step) < 0) {
            return LAYOUT_RETRY;
        }
        side_start = start;
        side_start.x += dir_step_x[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        side_start.y += dir_step_y[(travel_dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK];
        bend_x -= dir_step_x[travel_dir];
        bend_y -= dir_step_y[travel_dir];
        if (carve_corridor_toward_destination(&side_start, &end, CORRIDOR_REUSE_BEND, &bend_x, &bend_y, side_height,
                                              height_step) < 0) {
            return LAYOUT_RETRY;
        }
        start.x = end.x;
        start.y = end.y;
        if (dir_step_x[travel_dir] != 0) {
            if (cursor_x == dest_grid_x) {
                start.dir =
                    ((u32)compute_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) &
                    CORRIDOR_DIRECTION_MASK;
            }
        } else {
            if (cursor_y == dest_grid_y) {
                start.dir =
                    ((u32)compute_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) &
                    CORRIDOR_DIRECTION_MASK;
            }
        }
        cursor_x += dir_step_x[start.dir];
        cursor_y += dir_step_y[start.dir];
        travel_dir = start.dir;
    }
    return LAYOUT_ACCEPT;
}

/* Chooses or reuses corridor bends, marks its route, and returns the number of steps. */
s32 carve_corridor_and_count_steps(CorridorEndpoint *start, CorridorEndpoint *dest, s16 choose_offsets,
                                   s16 *bend_offset_x, s16 *bend_offset_y) {
    s16 count;
    s16 cx;
    s16 cy;
    s32 dir;
    s16 dstX;
    s16 dstY;
    s16 dirSlot;
    s16 rangeX;
    s16 rangeY;
    s16 bend_x;
    s16 bend_y;
    s32 end_x_distance_or_heading;
    s32 current_x;
    s32 dest_row;
    GameWork *gw;
    MapGrid *map;

    count = 0;
    cy = start->y;
    cx = start->x;
    current_x = cx;
    end_x_distance_or_heading = dest->x;
    end_x_distance_or_heading -= current_x;
    dir = (u16)start->dir;
    end_x_distance_or_heading = __builtin_abs(end_x_distance_or_heading);
    rangeX = end_x_distance_or_heading - CORRIDOR_BEND_MARGIN;
    gw = &g_game_work;
    dirSlot = dir;
    dstY = dest->y;
    map = &gw->map;
    dstX = dest->x;
    if (rangeX <= 0) {
        rangeX = 1;
    }
    bend_x = rangeX;
    if (bend_x > CORRIDOR_BEND_MARGIN) {
        bend_x = CORRIDOR_BEND_MARGIN;
    }
    rangeX -= bend_x;
    if (rangeX <= 0) {
        rangeX = 1;
    }

    dest_row = dstY;
    rangeY = __builtin_abs(dest_row - cy) - CORRIDOR_BEND_MARGIN;
    if (rangeY <= 0) {
        rangeY = 1;
    }
    bend_y = rangeY;
    if (bend_y > CORRIDOR_BEND_MARGIN) {
        bend_y = CORRIDOR_BEND_MARGIN;
    }
    rangeY -= bend_y;
    if (rangeY <= 0) {
        rangeY = 1;
    }

    if (choose_offsets != CORRIDOR_REUSE_BEND) {
        s16 random_offset;

        random_offset = (u16)generate_random_value() % rangeX;
        *bend_offset_x = random_offset;
        bend_x = cx + random_offset * dir_step_x[(s16)dir] + dir_step_x[(s16)dir] * bend_x;
        random_offset = (u16)generate_random_value() % rangeY;
        *bend_offset_y = random_offset;
        bend_y = cy + random_offset * dir_step_y[(s16)dir] + dir_step_y[(s16)dir] * bend_y;
    } else {
        bend_x = cx + *bend_offset_x * dir_step_x[(s16)dir] + dir_step_x[(s16)dir] * bend_x;
        bend_y = cy + *bend_offset_y * dir_step_y[(s16)dir] + dir_step_y[(s16)dir] * bend_y;
    }

    for (;;) {
        s32 ix;
        s32 iy;

        iy = cy;
        ix = cx;
        generation_cells[(iy << map->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
        generation_cells[(iy << map->shiftX) + ix].flags = GENERATION_CORRIDOR_TAKEN;
        if (ix == bend_x && iy == bend_y) {
            break;
        }
        count++;
        cx += dir_step_x[(s16)dir];
        cy += dir_step_y[(s16)dir];
    }

    if (bend_x != dstX || bend_y != dstY) {
        if (dir_step_x[dirSlot] != 0) {
            bend_y = dstY;
        } else {
            bend_x = dstX;
        }
        end_x_distance_or_heading = compute_planar_heading(cx, cy, bend_x, bend_y);
        for (;;) {
            s32 ix;
            s32 iy;

            iy = cy;
            ix = cx;
            generation_cells[(iy << map->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
            generation_cells[(iy << map->shiftX) + ix].flags = GENERATION_CORRIDOR_TAKEN;
            if (ix == bend_x && iy == bend_y) {
                break;
            }
            count++;
            cx += dir_step_x[((u32)end_x_distance_or_heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK];
            cy += dir_step_y[((u32)end_x_distance_or_heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK];
        }
    }

    if (bend_x != dstX || bend_y != dstY) {
        end_x_distance_or_heading = compute_planar_heading(cx, cy, dstX, dstY);
        for (;;) {
            s32 ix;
            s32 iy;

            iy = cy;
            ix = cx;
            generation_cells[(iy << map->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
            generation_cells[(iy << map->shiftX) + ix].flags = GENERATION_CORRIDOR_TAKEN;
            if (ix == dstX && iy == dstY) {
                break;
            }
            count++;
            cx += dir_step_x[((u32)end_x_distance_or_heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK];
            cy += dir_step_y[((u32)end_x_distance_or_heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK];
        }
    }
    return count;
}

/* Reserve the first part of the run and leave at least one possible offset. */
#define SPLIT_BEND_RANGE(range, lead)        \
    {                                        \
        if ((range) <= 0) {                  \
            (range) = 1;                     \
        }                                    \
        (lead) = (range);                    \
        if ((lead) > CORRIDOR_BEND_MARGIN) { \
            (lead) = CORRIDOR_BEND_MARGIN;   \
        }                                    \
        (range) -= (lead);                   \
        if ((range) <= 0) {                  \
            (range) = 1;                     \
        }                                    \
    }

/* Unless the cell is filled, a height difference of more than one floor step returns from the carver before writing it.
 * Consecutive legs both visit the bend, advancing the height only on a move. */
#define CARVE_CORRIDOR_LEG(map, x, y, dir, end_x, end_y, level, step, count) \
    for (;;) {                                                               \
        s32 row;                                                             \
        s32 column;                                                          \
        s16 height;                                                          \
        DungeonGenerationCell *cell;                                         \
        s32 gap;                                                             \
                                                                             \
        height = (level)->w.i & CORRIDOR_HEIGHT_MASK;                        \
        row = (y);                                                           \
        cell = &generation_cells[(row << (map)->shiftX) + (column = (x))];   \
        if (cell->height != CELL_HEIGHT_FILLED) {                             \
            gap = abs(cell->height - height);                                 \
            if (gap >= FLOOR_STEP_HEIGHT + 1) {                              \
                return -1;                                                   \
            }                                                                \
        }                                                                    \
        cell->height = height;                                                \
        if (column == (end_x) && row == (end_y)) {                           \
            break;                                                           \
        }                                                                    \
        (level)->v += *(step);                                               \
        (count)++;                                                           \
        (x) += dir_step_x[dir];                                              \
        (y) += dir_step_y[dir];                                              \
    }

/* Writes stepped corridor heights along the route, returning -1 for a height mismatch over 32. */
s16 carve_corridor_toward_destination(CorridorEndpoint *start, CorridorEndpoint *dest, s16 choose_offsets,
                                      s16 *bend_offset_x, s16 *bend_offset_y, Fixed1616 *corridor_height,
                                      s32 *height_step) {
    s16 steps;
    s16 cx;
    s16 cy;
    s16 dir;
    s16 dst_x;
    s16 dst_y;
    s16 start_dir;
    s16 range_x;
    s16 range_y;
    s16 lead_x;
    s16 lead_y;
    s16 bend_x;
    s16 bend_y;
    s32 delta_x;
    s32 dest_row;
    s32 start_row;
    GameWork *work;
    MapGrid *map;
    u32 heading;

    steps = 0;
    cy = start->y;
    cx = start->x;
    delta_x = dest->x;
    delta_x -= cx;
    dir = start->dir;
    delta_x = abs(delta_x);
    range_x = delta_x - CORRIDOR_BEND_MARGIN;
    work = &g_game_work;
    start_dir = dir;
    dst_y = dest->y;
    dst_x = dest->x;
    map = &work->map;
    SPLIT_BEND_RANGE(range_x, lead_x);

    dest_row = dst_y;
    start_row = cy;
    range_y = abs(dest_row - start_row) - CORRIDOR_BEND_MARGIN;
    SPLIT_BEND_RANGE(range_y, lead_y);

    /* The second side reuses the first side's offsets after the caller adjusts them. */
    if (choose_offsets != CORRIDOR_REUSE_BEND) {
        s16 random_offset;

        random_offset = (u16)generate_random_value() % range_x;
        *bend_offset_x = random_offset;
        bend_x = cx + random_offset * dir_step_x[dir] + dir_step_x[dir] * lead_x;
        random_offset = (u16)generate_random_value() % range_y;
        *bend_offset_y = random_offset;
        bend_y = cy + random_offset * dir_step_y[dir] + dir_step_y[dir] * lead_y;
    } else {
        bend_x = cx + *bend_offset_x * dir_step_x[dir] + dir_step_x[dir] * lead_x;
        bend_y = cy + *bend_offset_y * dir_step_y[dir] + dir_step_y[dir] * lead_y;
    }

    CARVE_CORRIDOR_LEG(map, cx, cy, dir, bend_x, bend_y, corridor_height, height_step, steps);

    if (bend_x != dst_x || bend_y != dst_y) {
        if (dir_step_x[start_dir] != 0) {
            bend_y = dst_y;
        } else {
            bend_x = dst_x;
        }
        heading = compute_planar_heading(cx, cy, bend_x, bend_y);
        dir = (heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK;
        CARVE_CORRIDOR_LEG(map, cx, cy, dir, bend_x, bend_y, corridor_height, height_step, steps);
    }

    if (bend_x != dst_x || bend_y != dst_y) {
        heading = compute_planar_heading(cx, cy, dst_x, dst_y);
        dir = (heading >> DIRECTION_SHIFT) & CORRIDOR_DIRECTION_MASK;
        CARVE_CORRIDOR_LEG(map, cx, cy, dir, dst_x, dst_y, corridor_height, height_step, steps);
    }
    return steps;
}

/* Tries perpendicular directions when the next cell is flagged; otherwise keeps the direction. */
s16 choose_unblocked_cardinal_direction(s16 x, s16 y, s16 dir) {
    s32 turn;
    s32 d;
    s16 nx;
    s16 ny;
    MapGrid *map = &g_game_work.map;

    nx = x + dir_step_x[dir];
    ny = y + dir_step_y[dir];
    if (generation_cells[(ny << map->shiftX) + nx].flags != GENERATION_FREE) {
        for (turn = DIRECTION_QUARTER_TURN; turn < 7; turn += DIRECTION_HALF_TURN) {
            d = (dir + turn) & CORRIDOR_DIRECTION_MASK;
            nx = x + dir_step_x[d];
            ny = y + dir_step_y[d];
            if (generation_cells[(ny << map->shiftX) + nx].flags == GENERATION_FREE) {
                return (dir + turn) & CORRIDOR_DIRECTION_MASK;
            }
        }
    }
    return dir;
}

/* Chooses a random point just outside the requested room edge, or (0, 0) for an inactive room. */
void pick_relative_room_edge_point(s16 side, s16 *out_x, s16 *out_y, DungeonRoom *room) {
    if (room->active == ROOM_INACTIVE) {
        *out_x = 0;
        *out_y = 0;
        return;
    }

    switch (side) {
    case MAP_DIR_POS_X:
        *out_x = room->w;
        *out_y = ((u16)generate_random_value() % (room->h - 2)) + 1;
        break;

    case MAP_DIR_POS_Y:
        *out_x = ((u16)generate_random_value() % (room->w - 2)) + 1;
        *out_y = room->h;
        break;

    case MAP_DIR_NEG_X:
        *out_x = -1;
        *out_y = ((u16)generate_random_value() % (room->h - 2)) + 1;
        break;

    default:
        *out_x = ((u16)generate_random_value() % (room->w - 2)) + 1;
        *out_y = -1;
        break;
    }
}

s32 is_value_within_inclusive_bounds(s16 value, s32 lower_bound, s16 upper_bound) {
    s32 in_range;
    s32 scaled_lower_bound;
    in_range = 0;
    scaled_lower_bound = lower_bound << 16;
    if ((value << 16) >= scaled_lower_bound) {
        in_range = upper_bound >= value;
    }
    return in_range;
}

/* Height step field retained in DungeonGenerationCell.flags after the path check. */
#define GENERATION_STEP_MASK 0xF /* Keep the floor step while clearing the room traversal marks */

/* Regenerates a room's terrain and features until its eligible tiles pass the traversal check. */
void generate_room_until_connected(DungeonRoom *region, s16 room_index) {
    do {
        fill_region_with_random_patches(region, room_index);
        /*
         * BUG: special rooms place items and traps before the path check. A retry redraws terrain without
         * clearing those records, leaving placements on the old layout.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        choose_random_region_feature(region, room_index);
    } while (check_room_connectivity(room_index) == 0);
    mask_generation_cell_rect(region->x, region->y, region->w, region->h, GENERATION_STEP_MASK);
}

/* Stands a pillar on every second tile of every second row of the room. */
void lower_blocked_tile_grid_in_room(DungeonRoom *rect, s32 room_index) {
    MapGrid *dungeon = &g_game_work.map;
    s32 parity;
    s32 x_end;
    s32 y_end;
    s32 x;
    s32 y;
    s32 initial_y;
    s32 initial_x;
    s32 initial_width;
    s32 initial_height;
    s32 y_parity;
    DungeonGenerationCell *tile;

    parity = generate_random_value() & 1;
    initial_y = rect->y;
    initial_x = rect->x;
    initial_width = rect->w;
    initial_height = rect->h;
    x_end = initial_x + initial_width;
    y_end = initial_y + initial_height;
    y = initial_y;

    if (y < y_end) {
        do {
            x = rect->x;
            if (x < x_end) {
                y_parity = y & 1;
                do {
                    if (((x & 1) == parity) && (y_parity == parity)) {
                        tile = &generation_cells[(y << dungeon->shiftX) + x];
                        tile->kind = (tile->flags >> 1) + CELL_KIND_PILLAR;
                        tile->height -= PILLAR_BASE_DEPTH;
                        tile->flags |= TILE_BLOCKED;
                    }
                    x++;
                } while (x < x_end);
            }
            y++;
        } while (y < y_end);
    }
}

/* Bounds on the amount stored for a monster den. */
enum MonsterDenSize {
    DEN_AMOUNT_MAX = 0x1C, /* Store at most this amount in a monster den */
    DEN_AMOUNT_LIMIT = 0x1D, /* Clamp rolls at or above this threshold */
};

/* Puts a hidden monster den on a random tile of the room, unless spawns are disabled or no floor object slot is
 * free. It stores a quarter of the room's area plus 0 to 7, at most 28; when the den is set off, one monster more
 * than the stored number is tried. */
void place_monster_den_in_room(DungeonRoom *room, s32 unused) {
    DungeonFloorObjectPosition *trap_position;
    s16 raw_size;
    s16 size;
    s32 room_area;
    s32 random_bonus;
    s32 x_offset;
    s32 slot_index;
    s32 y_offset;
    DungeonItemEntry *trap_entry;
    if (!((dungeon_floor_flags)&FLOOR_NO_SPAWNS)) {
        random_bonus = generate_random_value() & ROOM_FEATURE_BONUS_MASK;
        room_area = room->h * room->w;
        raw_size = (room_area >> 2) + random_bonus;
        size = raw_size;
        if (raw_size >= DEN_AMOUNT_LIMIT) {
            size = DEN_AMOUNT_MAX;
        }
        slot_index = 0;
        for (; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
            trap_entry = &floor_objects[slot_index];
            trap_position = &dungeon_floor_object_positions[slot_index];
            if (trap_entry->kind == ITEM_KIND_NONE) {
                x_offset = random_dungeon_range_16(0, (room->w - 1) & 0xFFFF);
                y_offset = random_dungeon_range_16(0, (room->h - 1) & 0xFFFF);
                trap_position->x = room->x + x_offset;
                trap_position->y = room->y + y_offset;
                trap_entry->subtype = TRAP_ID_MONSTER_DEN;
                trap_entry->kind = ITEM_KIND_TRAP;
                trap_entry->flags = TRAP_HIDDEN | TRAP_STAYS_HIDDEN;
                trap_entry->amount = size;
                trap_position->sprite_source = NULL;
                return;
            }
        }
    }
}

/* Limits for the descending slot_index loop in place_room_trap_records. */
enum RoomTrapLimit {
    ROOM_TRAP_LAST_SLOT = 28, /* Start no higher than this floor object index */
    ROOM_TRAP_SLOT_LIMIT = 29, /* Clamp any computed starting index at or beyond this exclusive limit */
};

/* Places randomly chosen traps on eligible room tiles and marks those tiles occupied. */
void place_room_trap_records(DungeonRoom *rect, s32 room_index) {
    u16 tile_flags;
    s16 slot_limit_calc;
    s16 slot_limit;
    s16 trap_subtype;
    s16 stored_subtype;
    s32 special_roll;
    s32 slot_index;
    u32 kind_roll;
    u16 item_flags;
    ItemCategory *item_category_table;
    s32 x_offset;
    s32 y_offset;

    special_roll = generate_random_value() & 0xFF;
    slot_limit_calc = ((rect->h * rect->w) >> 3) +
                      (generate_random_value() & ROOM_FEATURE_BONUS_MASK);
    slot_limit = slot_limit_calc;
    if (slot_limit_calc >= ROOM_TRAP_SLOT_LIMIT) {
        slot_limit = ROOM_TRAP_LAST_SLOT;
    }
    slot_index = slot_limit;

    if (slot_index >= 0) {
        item_category_table = item_category_groups;

        /*
         * BUG: trap rooms overwrite spawn slots, including zero, without checking for existing entries. On
         * floor 31 this can replace the reserved Beldo vision.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        for (; slot_index >= 0; slot_index--) {
            x_offset = random_dungeon_range_16(0, (rect->w - 1) & 0xFFFF);
            y_offset = random_dungeon_range_16(0, (rect->h - 1) & 0xFFFF);
            get_offset_map_cell_value_and_flags(rect->x + x_offset - 1,
                                                rect->y + y_offset, MAP_DIR_POS_X, &tile_flags);
            if (!(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
                dungeon_floor_object_positions[slot_index].x = rect->x + x_offset;
                dungeon_floor_object_positions[slot_index].y = rect->y + y_offset;
                if (special_roll == 0) {
                    floor_objects[slot_index].subtype = TRAP_ID_BOMB;
                } else {
                    ShortItemRecord *trap_records;

                    kind_roll = generate_random_value() & 0xFFFF;
                    trap_subtype = (kind_roll % 19) + 1;
                    trap_records = item_category_table[ITEM_KIND_TRAP].records.brief;
                    item_flags = trap_records[trap_subtype].flags;
                    stored_subtype = trap_subtype;
                    if ((item_flags & ITEM_RARITY_MASK) == ITEM_RARITY_MASK) {
                        continue;
                    }
                    floor_objects[slot_index].subtype = stored_subtype;
                }
                floor_objects[slot_index].kind = ITEM_KIND_TRAP;
                floor_objects[slot_index].flags = TRAP_HIDDEN;
                floor_objects[slot_index].amount = 0;
                set_tile_flags_or_count_occupant(dungeon_floor_object_positions[slot_index].x,
                                                 dungeon_floor_object_positions[slot_index].y,
                                                 TILE_HAS_OBJECT);
            }
        }
    }
}

/* Largest starting index for scatter_floor_items_in_room. */
#define ROOM_ITEM_LAST_SLOT 0x3C /* Cap the highest ground item slot tried when scattering room loot */

/* Places random floor items in the room and marks eligible item tiles. */
void scatter_floor_items_in_room(DungeonRoom *region, s32 unused) {
    DungeonItemPosition *position;
    u16 tile_flags;
    s16 last_slot;
    s32 i;
    s32 x;
    s32 y;

    last_slot = ((region->h * region->w) >> 6) + (generate_random_value() & ROOM_FEATURE_BONUS_MASK) + 4;
    if (last_slot > ROOM_ITEM_LAST_SLOT) {
        last_slot = ROOM_ITEM_LAST_SLOT;
    }
    for (i = last_slot; i >= 0; i--) {
        position = &dungeon_ground_item_positions[i];
        x = random_dungeon_range_16(0, (region->w - 1) & 0xFFFF);
        y = random_dungeon_range_16(0, (region->h - 1) & 0xFFFF);
        position->x = region->x + x;
        position->y = region->y + y;
        if (get_offset_map_cell_value_and_flags(position->x - 1, position->y, MAP_DIR_POS_X, &tile_flags) ==
                CELL_KIND_EMPTY ||
            !(tile_flags & TILE_NO_ITEM_MASK)) {
            set_tile_flags_or_count_occupant(position->x, position->y, TILE_HAS_ITEM);
            /*
             * BUG: item rooms fill the low item slots before ordinary population and skip special
             * selection here. If every slot below the ordinary item limit is filled, population never calls the
             * special selector, suppressing the Blue Collar or Healing Herb instead of reserving a slot for it.
             * Found and documented by the Azure Dreams community (adrando.com/guide/bugs.html).
             */
            select_floor_item_with_special_overrides(&dungeon_ground_items[i].kind, &dungeon_ground_items[i].subtype, 0,
                                                     FLOOR_SKIP_SPECIAL);
        }
    }
}

/* Special cases of feature_roll in choose_random_region_feature. */
enum RoomFeatureRoll {
    FEATURE_TAG_ONLY = 0, /* Give the room the item room tag without scattering items */
    FEATURE_MONSTER_DEN = 1, /* Try to place a monster den if the floor still allows a special feature */
    FEATURE_ITEMS = 2, /* Scatter floor items if the floor still allows a special feature */
    FEATURE_TRAPS = 4, /* Place traps if the floor still allows a special feature */
    FEATURE_PILLAR_GRID_A = 5, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_B = 6, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_C = 7, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_D = 8, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_E = 9, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_F = 10, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_G = 11, /* Stand a pillar on every second tile of every second row */
    FEATURE_PILLAR_GRID_H = 12, /* Stand a pillar on every second tile of every second row */
};

/* Rolls for a special room feature or changes tile heights, allowing only one special feature. */
void choose_random_region_feature(DungeonRoom *region, s32 room_index) {
    u32 feature_roll;
    s16 saved_room_index = room_index;

    region->active = ROOM_ORDINARY;
    feature_roll = generate_random_value() & 0xFF;
    switch (feature_roll) {
    case FEATURE_TAG_ONLY:
        region->active = ROOM_ITEM_TAG;
        return;
    case FEATURE_MONSTER_DEN:
        if (generation_special_feature_placed != 0) {
            break;
        }
        region->active = ROOM_MONSTER_DEN;
        generation_special_feature_placed = 1;
        place_monster_den_in_room(region, saved_room_index);
        return;
    case FEATURE_ITEMS:
        if (generation_special_feature_placed != 0) {
            break;
        }
        generation_special_feature_placed = 1;
        region->active = ROOM_ITEM_TAG;
        scatter_floor_items_in_room(region, saved_room_index);
        return;
    case FEATURE_TRAPS:
        if (generation_special_feature_placed != 0) {
            break;
        }
        generation_special_feature_placed = 1;
        region->active = ROOM_TRAPS;
        place_room_trap_records(region, saved_room_index);
        return;
    case FEATURE_PILLAR_GRID_A:
    case FEATURE_PILLAR_GRID_B:
    case FEATURE_PILLAR_GRID_C:
    case FEATURE_PILLAR_GRID_D:
    case FEATURE_PILLAR_GRID_E:
    case FEATURE_PILLAR_GRID_F:
    case FEATURE_PILLAR_GRID_G:
    case FEATURE_PILLAR_GRID_H:
        lower_blocked_tile_grid_in_room(region, saved_room_index);
    }
}

/* Fills room terrain, adds random raised or lowered patches, and writes its border. */
void fill_region_with_random_patches(DungeonRoom *rect, s32 room_index) {
    u32 base_height = rect->base_height;
    s16 left;
    s16 top;
    u16 width;
    u16 height;
    s16 right;
    s16 bottom;
    s16 patch_x;
    s16 patch_y;
    s16 scan_x;
    s16 scan_y;
    s16 cell_x;
    s32 patches_left;
    s16 patch_width;
    s16 patch_height;
    s16 cols_left;
    s16 rows_left;
    s16 signed_width;
    s16 signed_height;
    s32 size_sum;
    s32 patch_count;
    u16 swap_styles;
    s16 patch_style;
    s16 fill_height;
    s32 raise_height_hi;
    DungeonGenerationCell *cell;
    s32 patch_row;
    s32 right_hi;
    u32 col_hi;
    MapGrid *map = &scene_geometry;

    left = rect->x;
    top = rect->y;
    width = rect->w;
    height = rect->h;
    right = left + width;
    bottom = top + height;
    fill_height = base_height - 128;
    scan_y = top;

    if (top < bottom) {
        for (; scan_y < bottom; scan_y++) {
            scan_x = left;
            if ((left << 16) <
                (right_hi = right << 16)) {
                do {
                    col_hi = scan_x << 16;
                    scan_x++;
                    cell = &generation_cells[(scan_y << map->shiftX) +
                                             ((s32)col_hi >> 16)];
                    cell->kind = CELL_KIND_FLOOR + FLOOR_STEP_INITIAL;
                    cell->height = fill_height;
                    cell->flags = FLOOR_STEP_INITIAL;
                } while (scan_x < (right_hi >> 16));
            }
        }
    }
    swap_styles = generate_random_value() & 1;
    signed_width = width;
    signed_height = height;
    size_sum = signed_width + signed_height;

    if (size_sum < 0) {
        size_sum += 3;
    }
    patch_count = size_sum >> 2;
    if (dungeon_room_count < 5) {
        patch_count = size_sum >> 4;
    }
    patches_left = patch_count;
    if (patch_count > 0) {
        do {
            patch_x = left + ((generate_random_value() & 0xFFFF) % signed_width);
            patch_y = top + ((generate_random_value() & 0xFFFF) % signed_height);
            scan_x = patch_x;
            scan_y = patch_y;
            patch_width = ((signed_width - (patch_x - left)) / 2 + (generate_random_value() & 7)) - 4;
            patch_height = ((signed_height - (patch_y - top)) / 2 + (generate_random_value() & 7)) - 4;
            patch_style = (generate_random_value() & 7) != 0;

            rows_left = patch_height;
            if (patch_height > 0) {
                do {
                    s32 row_hi = scan_y << 16;
                    s32 column_hi;
                    s16 coord_or_swap = row_hi >> 16;
                    if (coord_or_swap < bottom) {
                        cell_x = scan_x;
                        cols_left = patch_width;

                        if (cols_left > 0) {
                            s32 row_style;

                            patch_row = coord_or_swap;
                            row_style = patch_style;
                            raise_height_hi = (base_height - 64) << 16;
                            do {
                                s32 lower_height;
                                DungeonGenerationCell *patch_cell;
                                column_hi = cell_x << 16;
                                coord_or_swap = column_hi >> 16;
                                if (coord_or_swap < right) {
                                    cell = &generation_cells[(patch_row << map->shiftX) + coord_or_swap];
                                    coord_or_swap = swap_styles;
                                    if (coord_or_swap != 0) {
                                        patch_cell = cell;
                                        if (row_style != 0) {
                                            raise_floor_cell_one_step(patch_cell, raise_height_hi >> 16);
                                        } else {
                                            lower_height = base_height - 192;
                                            lower_floor_cell_one_step(patch_cell, lower_height);
                                        }
                                    } else {
                                        patch_cell = cell;
                                        if (row_style != 0) {
                                            lower_height = base_height - 192;
                                            lower_floor_cell_one_step(patch_cell, lower_height);
                                        } else {
                                            raise_floor_cell_one_step(patch_cell, raise_height_hi >> 16);
                                        }
                                    }
                                }
                                cols_left--;
                                cell_x++;
                            } while (cols_left > 0);
                        }
                    }
                    rows_left--;
                    scan_y++;
                } while (rows_left > 0);
            }
            patches_left--;
        } while (patches_left > 0);
    }
    write_rectangular_border(left, top, right, bottom, base_height);
}

/* Writes corner and edge tile kinds, heights, and flags around a rectangle. */
void write_rectangular_border(s16 left_x, s16 top_y, s16 right_x, s16 bottom_y, s16 base_height) {
    DungeonGenerationCell *tile;
    DungeonGenerationCell *opposite_tile;
    MapGrid *map;
    s16 border_height;
    s16 x;
    s16 y;
    map = &g_game_work.map;
    tile = &generation_border_cell_base_alias[((top_y - 1) << map->shiftX) + left_x];
    tile->kind = CELL_KIND_ROOM_TOP_LEFT;
    border_height = base_height + 64;
    tile->height = border_height;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[((top_y - 1) << map->shiftX) + right_x] + 1;
    tile->kind = CELL_KIND_ROOM_TOP_RIGHT;
    tile->height = border_height;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[(bottom_y << map->shiftX) + left_x];
    tile->kind = CELL_KIND_ROOM_BOTTOM_LEFT;
    tile->height = border_height;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[(bottom_y << map->shiftX) + right_x] + 1;
    tile->kind = CELL_KIND_ROOM_BOTTOM_RIGHT;
    tile->height = border_height;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[((top_y - 1) << map->shiftX) + left_x] + 1;
    opposite_tile = &generation_border_cell_base_alias[(bottom_y << map->shiftX) + left_x] + 1;
    x = left_x;
    if (left_x < right_x) {
        do {
            x++;
            tile->kind = CELL_KIND_ROOM_EDGE_TOP;
            opposite_tile->kind = CELL_KIND_ROOM_EDGE_BOTTOM;
            opposite_tile->height = border_height;
            tile->height = border_height;
            opposite_tile->flags = FLOOR_STEP_TOP;
            tile->flags = FLOOR_STEP_TOP;
            tile++;
            opposite_tile++;
        } while (x < right_x);
    }

    y = top_y;
    tile = &generation_border_cell_base_alias[(y << map->shiftX) + left_x];
    opposite_tile = &generation_border_cell_base_alias[(y << map->shiftX) + right_x] + 1;
    if (y < bottom_y) {
        do {
            y++;
            tile->kind = CELL_KIND_ROOM_EDGE_LEFT;
            opposite_tile->kind = CELL_KIND_ROOM_EDGE_RIGHT;
            opposite_tile->height = border_height;
            tile->height = border_height;
            opposite_tile->flags = FLOOR_STEP_TOP;
            tile->flags = FLOOR_STEP_TOP;
            tile += 1 << map->shiftX;
            opposite_tile += 1 << map->shiftX;
        } while (y < bottom_y);
    }
}

/* Deactivates the room and clears its generation cells, including the surrounding margin. */
void clear_region_grid_rectangle(DungeonRoom *region) {
    s16 row;
    s16 cells_left;
    DungeonGenerationCell *cell;
    MapGrid *grid_config;
    s16 first_row;
    s16 next_row;
    s16 end_row;
    s16 remaining;
    s16 row_width;
    grid_config = &g_game_work.map;
    region->active = ROOM_INACTIVE;
    first_row = region->y - 1;
    row = first_row;
    end_row = first_row + region->h + 2;
    if ((first_row << 16) < (end_row << 16)) {
        do {
            cell = &generation_border_cell_base_alias[(row << grid_config->shiftX) + region->x];
            row_width = region->w + 2;
            cells_left = row_width;
            if (row_width > 0) {
                do {
                    remaining = cells_left - 1;
                    cells_left = remaining;
                    cell->kind = CELL_KIND_EMPTY;
                    cell->height = 0;
                    cell->flags = 0;
                    cell++;
                } while (remaining > 0);
            }
            next_row = row + 1;
            row = next_row;
        } while (next_row < end_row);
    }
}

/*
 * Below the top step, counts one step and adds FLOOR_STEP_HEIGHT to the cell height.
 */
void raise_floor_cell_one_step(DungeonGenerationCell *step_state, s32 unused_height) {
    if (step_state->flags < FLOOR_STEP_TOP) {
        step_state->kind++;
        step_state->height += FLOOR_STEP_HEIGHT;
        step_state->flags++;
    }
}

/* Above the bottom step, counts one step less and subtracts FLOOR_STEP_HEIGHT from the cell height.
 */
void lower_floor_cell_one_step(DungeonGenerationCell *step_state, s16 unused_height) {
    if ((s16)step_state->flags > FLOOR_STEP_BOTTOM) {
        step_state->kind--;
        step_state->height -= FLOOR_STEP_HEIGHT;
        step_state->flags--;
    }
}

/* Returns the lowest signed cell value along a sequence of grid coordinates. */
s16 get_minimum_stepped_cell_value(s32 x, s32 y, s32 count, s16 x_step, s16 y_step) {
    s32 remaining = count - 1;
    s16 row_shift = g_game_work.map.shiftX;
    s16 min_value;
    DungeonGenerationCell *record;

    record = &generation_cells[((y << row_shift) + x)];
    x += x_step;
    y += y_step;
    min_value = record->height;
    if (remaining > 0) {
        do {
            record = &generation_cells[((y << row_shift) + x)];
            if (record->height < min_value) {
                min_value = record->height;
            }
            x += x_step;
            remaining -= 1;
            y += y_step;
        } while (remaining > 0);
    }
    return min_value;
}

/* Give ordinary floor tiles a checkerboard pattern in each active room. Use the alternate tile where x and y are
 * both even or both odd. */
void checker_floor_tiles_in_rooms(void) {
    DungeonRoom *area;
    MapGrid *map_config = &g_game_work.map;
    u16 *tile_id;
    s32 area_index;
    s32 x;
    s32 y;
    s32 start_x;
    s32 width;
    s32 height;
    s32 x_end;
    s32 y_end;
    s32 amount_small;
    s32 amount_large;

    area_index = 0;
    amount_small = 0x20;
    amount_large = 0x100;
    area = dungeon_rooms;

outer_loop:
    if (area->active != ROOM_INACTIVE) {
        y = area->y;
        start_x = area->x;
        width = area->w;
        height = area->h;
        x_end = start_x + width;
        y_end = y + height;
        for (; y < y_end; y++) {
            x = area->x;
            if (x < x_end) {
x_loop_done:
                tile_id = &generation_cells[(y << map_config->shiftX) + x].kind;
                if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR, amount_small);
                    if ((y & 1) ? (x & 1) : !(x & 1)) {
                        *tile_id += CELL_KIND_FLOOR_ALTERNATE - CELL_KIND_FLOOR;
                    }
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT,
                                                            CELL_KIND_FLOOR_EXIT + FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT,
                                                            CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT + FLOOR_STEP_TOP) !=
                           0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT,
                                                            CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT +
                                                                FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT,
                                                            CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT +
                                                                FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_DECOR_A, CELL_KIND_DECOR_A_LAST) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_DECOR_A, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_DECOR_B, CELL_KIND_DECOR_B_LAST) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_DECOR_B, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_DECOR_C, CELL_KIND_DECOR_C_LAST) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_DECOR_C, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_DECOR_D, CELL_KIND_DECOR_D_LAST) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_DECOR_D, amount_large);
                }
                x++;
                if (x >= x_end) {
                    continue;
                }
                goto x_loop_done;
            }
        }
    }
    area_index++;
    area++;
    if (area_index >= DUNGEON_ROOM_CAPACITY) {
        return;
    }
    goto outer_loop;
}

/* Does nothing: called for each floor tile of a decorated kind with the first number of its kind range and an amount. */
void empty_floor_tile_hook(s32 x, s32 y, u16 *tile, s32 kind, s32 amount) {}
