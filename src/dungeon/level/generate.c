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
/* Floor layout loading, random room and corridor generation, and special room placement. */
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
        entry->kind = 0;
        entry->flags = 0;
        entry->height = 0;
        entry++;
    }
}

/* Keeps only the requested flag bits in each generation cell within the rectangle. */
void mask_generation_cell_rect(s16 start_x, s16 start_y, s16 rect_width, s16 rect_height, u16 mask)
{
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

/* Calls mask_generation_cell_rect with 0, 0, 0x40, 0x40, 0. */
void clear_generation_cell_masks(void) {
    mask_generation_cell_rect(0, 0, 0x40, 0x40, 0);
}

/* Clears the flags in each dungeon-room record. */
void clear_dungeon_room_flags(void) {
    DungeonRoom *entry;
    s32 remaining;

    entry = dungeon_rooms;
    for (remaining = 0x24; remaining > 0; remaining--) {
        entry->flags = 0;
        entry++;
    }
}

/* Returns the first nonzero generation mark in the rectangle, or -1 for invalid bounds. */
s16 find_first_nonzero_rectangle_field(s16 start_x, s16 start_y, s16 width, s16 height) {
    MapGrid *config;
    s32 shifted_x;
    s32 shifted_width;
    s32 row;
    s32 rows_left;

    row = start_y;
    if (row <= 0) {
        return -1;
    }
    shifted_x = start_x << 16;
    if ((shifted_x >> 16) <= 0) {
        goto ret_err;
    }
    config = &g_game_work.map;
    if (row + height >= (1 << config->shiftY)) {
        return -1;
    }
    shifted_width = width << 16;
    if ((shifted_x >> 16) + (shifted_width >> 16) >= (1 << config->shiftX)) {
ret_err:
        return -1;
    }
    rows_left = height;
    while (rows_left > 0) {
        s32 cols_left;
        s32 x;

        cols_left = shifted_width >> 16;
        x = shifted_x >> 16;
        while (cols_left > 0) {
            DungeonGenerationCell *cell;

            cell = &generation_cells[(row << config->shiftX) + x];
            if (cell->flags != 0) {
                return cell->flags;
            }
            cols_left -= 1;
            x += 1;
        }
        rows_left -= 1;
        row += 1;
    }
    return 0;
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
    while (entry_index < 0x24) {
        if (read_entry->active != 0) {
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
    if (entry_count < 0x24) {
        do {
            dungeon_rooms[entry_index].active = 0;
            dungeon_rooms[entry_index].entry_count = 0;
            dungeon_rooms[entry_index].entries = 0;
        } while (++entry_index < 0x24);
    }
    dungeon_room_count = entry_count;
}

void clear_generation_region_entries(void) {
    s32 i;

    for (i = 0x23; i >= 0; i--) {
        dungeon_rooms[i].active = 0;
        dungeon_rooms[i].entry_count = 0;
        dungeon_rooms[i].entries = 0;
    }
}

/* Appends coordinates and a value to an active room's cell list. */
void append_generation_region_entry(s16 row_index, s16 x, s16 y, s16 kind) {
    s16 count;

    if (dungeon_rooms[row_index].active != 0) {
        count = dungeon_rooms[row_index].entry_count;
        dungeon_rooms[row_index].entries = generation_region_cell_entries[row_index];
        dungeon_rooms[row_index].entry_count = count + 1;
        generation_region_cell_entries[row_index][count].kind = kind;
        generation_region_cell_entries[row_index][count].x = x;
        generation_region_cell_entries[row_index][count].y = y;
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
    s32 marker_count;
    s32 slot_index;

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_SECOND_TOWER || current_dungeon_floor != DUNGEON_TOP_FLOOR) {
        for (marker_count = 0; marker_count < 4; marker_count++) {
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
            marker = &markers[marker_count];
            marker->kind = FLOOR_MARKER_ELEVATOR;
            marker->x = x;
            marker->y = y;
            cells[x + (y << grid->shiftX)].height -= 0x20;
            marker->height = cells[x + (y << grid->shiftX)].height;
            cells[x + (y << grid->shiftX)].kind = CELL_KIND_ELEVATOR;
            set_tile_flags_or_count_occupant(x, y, TILE_HAS_OBJECT);
            if ((generate_random_value() & 0x3F) != 0) {
                break;
            }
        }

        for (marker_count++; marker_count < 4; marker_count++) {
            markers[marker_count].kind = 0;
        }
    }
}

/* Writes blocked border tiles around the generation grid. */
void initialize_grid_border_cells(void)
{
    s32 edge_index;
    DungeonGenerationCell *cell;
    MapGrid *grid_config = &g_game_work.map;

    edge_index = 0;
    if ((1 << grid_config->shiftY) > 0) {
        s32 border_type = CELL_KIND_BLOCK;
        s32 border_attr = CELL_HEIGHT_BORDER;
        s32 step = 1;

        do {
            cell = &generation_cells[edge_index << grid_config->shiftX];
            cell->kind = border_type;
            cell->height = border_attr;
            cell->flags |= TILE_BLOCKED | TILE_SHOWS_NEIGHBOR_SIDES;

            cell = &generation_cells[((step + edge_index) << grid_config->shiftX) - 1];
            cell->kind = border_type;
            cell->height = border_attr;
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

    height = find_lowest_eligible_surface(region_id, &x, &y, 0);
    if (height >= 0x200) {
        return 0;
    }
    cell = x + (y << map->shiftX);
    cells[cell].flags |= GENERATION_VISITED;
    steps = count_unblocked_cells_in_generation_region(region_id);
    for (;;) {
        next_direction = -1;
        open_count = 0;
        for (direction = 7; direction >= 0; direction--) {
            if (classify_directional_movement(x, y, height, direction) != 0) {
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
            if (height >= 0x200) {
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
    MapGrid *state = &g_game_work.map;
    s16 height = region->h;
    s16 y = region->y;
    s16 rows_left = height;

    if (height > 0) {
        DungeonRoom *entry = region;

        while (rows_left > 0) {
            DungeonGenerationCell *cell = (DungeonGenerationCell *)state->cells + (y << state->shiftX) + entry->x;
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

/* Finds the lowest floor among a room's eligible tiles, stores that tile and returns its height, or 0x200 if none
 * qualifies. */
s16 find_lowest_eligible_surface(s16 rect_index, s16 *out_x, s16 *out_y, s16 check_flags)
{
    s16 best_value;
    s16 rows_left;
    s16 cols_left;
    s16 tile_y;
    s16 tile_x;
    s16 tile_value;
    s32 row_index;
    u16 flags;
    s32 tile_center_y;
    DungeonGenerationCell *cells;
    MapGrid *state;

    best_value = -0x200;
    rows_left = dungeon_rooms[rect_index].h;
    tile_y = dungeon_rooms[rect_index].y;
    state = &g_game_work.map;
    cells = state->cells;
    if (rows_left > 0) {
        do {
            cols_left = dungeon_rooms[rect_index].w;
            tile_x = dungeon_rooms[rect_index].x;
            if (cols_left > 0) {
                row_index = tile_y;
                tile_center_y = tile_center(row_index);
                do {
                    flags = cells[tile_x
                        + (row_index << state->shiftX)].flags;
                    if (!(flags & (TILE_BLOCKED | TILE_HOVER_ONLY))
                        && ((check_flags == 0)
                            || ((flags & (GENERATION_VISITED | GENERATION_SEEN)) == GENERATION_SEEN))) {
                        tile_value = sample_terrain_surface_height(tile_center(tile_x), tile_center_y,
                            TERRAIN_FROM_TOP);
                        if (tile_value < TERRAIN_NO_FLOOR) {
                            if (best_value < tile_value) {
                                *out_x = tile_x;
                                best_value = tile_value;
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
    if (best_value == -0x200) {
        best_value = 0x200;
    }
    return best_value;
}


/* Returns the first unvisited frontier tile's surface height and coordinates, or 0x200. */
s16 find_unvisited_frontier_cell_in_room(s16 record_id, s16 *out_x, s16 *out_y, s32 search_mode)
{
    s16 rows_left;
    s16 cols_left;
    s16 y;
    s16 x;
    s16 cell_result;
    s32 row;
    u16 flags;
    s32 center_y;
    DungeonGenerationCell *cell;
    MapGrid *state;

    rows_left = dungeon_rooms[record_id].h;
    y = dungeon_rooms[record_id].y;
    state = &g_game_work.map;
    if (rows_left > 0) {
        do {
            row = y;
            x = dungeon_rooms[record_id].x;
            cols_left = dungeon_rooms[record_id].w;
            cell = (DungeonGenerationCell *)state->cells + (row << state->shiftX) + x;
            if (cols_left > 0) {
                center_y = tile_center(row);
                do {
                    flags = cell->flags;
                    if (!(flags & (TILE_BLOCKED | TILE_HOVER_ONLY))) {
                        if ((flags & (GENERATION_VISITED | GENERATION_SEEN)) == GENERATION_SEEN) {
                            cell_result = sample_terrain_surface_height(tile_center(x), center_y, TERRAIN_FROM_TOP);
                            if (cell_result < TERRAIN_NO_FLOOR) {
                                *out_x = x;
                                *out_y = y;
                                return cell_result;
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
    return 0x200;
}

/* Checks a step in one direction: returns 2 if the floor there is level or higher, 1 for a drop of up to 32 units, or
 * 0 if blocked or deeper. */
s16 classify_directional_movement(s16 input_x, s16 input_y, s32 current_height, s16 direction)
{
    u16 tile_flags;
    s16 probe_height;
    s16 target_height;
    s16 next_x;
    s16 next_y;

    probe_height = current_height - 0x20;
    if (check_diagonal_side_height(direction & 0xFFFF, input_x, input_y, probe_height) == 0) {
        return 0;
    }

    if (get_offset_map_cell_value_and_flags(input_x, input_y, direction, &tile_flags) == 0) {
        return 0;
    }

    next_x = input_x + dir_step_x[direction];
    next_y = input_y + dir_step_y[direction];
    if (tile_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
        return 0;
    }

    target_height = sample_terrain_surface_height(tile_center(next_x), tile_center(next_y),
        probe_height);
    if (target_height < TERRAIN_NO_FLOOR) {
        if ((s16)current_height >= target_height) {
            return 2;
        }
        if ((target_height - (s16)current_height) < 0x21) {
            return 1;
        }
    }
    return 0;
}


/* Loads a fixed floor's rooms, elevators, items, objects, and compressed terrain from CD. */
void load_dungeon_layout(s16 layout_number)
{
    MapGrid *cfg;
    DungeonGenerationCell *map;
    DungeonItemPosition *placed_record;
    u8 *data;
    FloorLayoutHeader *layout_data;
    FloorLayoutRoom *room;
    s32 entry_index;
    s16 layout_index;
    s32 x_or_marker;
    struct CdReadCommand *layout_descriptor;
    s32 map_value;
    u16 tile_value;
    u16 shift_y;

    layout_index = layout_number - 1;
    layout_data = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = layout_data;
    layout_descriptor = floor_layout_resource_descriptors[layout_index];
    cfg = &g_game_work.map;
    map = cfg->cells;
    Control_CD(CdlReadN, layout_descriptor, 0);
    drain_cd_command_queue();
    entry_index = 0;

    room = layout_data->rooms;
    cfg->shiftX = layout_data->shift_x;
    cfg->maskX = (1 << cfg->shiftX) - 1;
    shift_y = layout_data->shift_y;
    cfg->spanX = 64 << cfg->shiftX;
    cfg->shiftY = shift_y;
    cfg->maskY = (1 << cfg->shiftY) - 1;
    cfg->spanY = 64 << cfg->shiftY;

    while (room->w != 0) {
        dungeon_rooms[entry_index].active = 1;
        dungeon_rooms[entry_index].x = room->x;
        dungeon_rooms[entry_index].y = room->y;
        dungeon_rooms[entry_index].w = room->w;
        dungeon_rooms[entry_index].h = room->h;
        dungeon_rooms[entry_index].entry_count = 0;
        room++;
        data = (u8 *)room;
        while (*data != 0) {
            dungeon_rooms[entry_index].entries = generation_region_cell_entries[entry_index];
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].x = *data++;
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].y = *data++;
            generation_region_cell_entries[entry_index][dungeon_rooms[entry_index].entry_count].kind = *data;
            data += 2;
            dungeon_rooms[entry_index].entry_count++;
        }
        entry_index++;
        data += 2;
        room = (FloorLayoutRoom *)data;
    }
    room++;
    data = (u8 *)room;
    dungeon_room_count = entry_index;
    entry_index = 0;
    while (*data != 0) {
        dungeon_floor_marker_entries[entry_index].kind = data[2] + 2;
        dungeon_floor_marker_entries[entry_index].x = data[0];
        dungeon_floor_marker_entries[entry_index].y = data[1];
        tile_value = map[data[0] + (data[1] << cfg->shiftX)].height - 32;
        map[data[0] + (data[1] << cfg->shiftX)].height = tile_value;
        dungeon_floor_marker_entries[entry_index].height = tile_value;
        if (dungeon_floor_marker_entries[entry_index].kind == FLOOR_MARKER_ELEVATOR) {
            map[data[0] + (data[1] << cfg->shiftX)].kind = CELL_KIND_ELEVATOR;
        }
        set_tile_flags_or_count_occupant(data[0], data[1], TILE_HAS_OBJECT);
        entry_index++;
        data += 4;
    }
    if (try_add_second_tower_entry(entry_index) != 0) {
        entry_index++;
    }
    floor_layout_loaded = 1;
    entry_index++;
    while (entry_index < 4) {
        dungeon_floor_marker_entries[entry_index].kind = 0;
        entry_index++;
    }

    data += 2;
    entry_index = 0;
    while ((x_or_marker = *data) != 0) {
        if (x_or_marker == FLOOR_LIST_COMPLETE) {
            floor_loaded_content_flags[0] |= FLOOR_ITEMS_COMPLETE;
            data += 6;
            break;
        }
        data++;
        dungeon_ground_item_positions[entry_index].x = x_or_marker;
        dungeon_ground_item_positions[entry_index].y = *data++;
        dungeon_ground_items[entry_index].subtype = *data++;
        dungeon_ground_items[entry_index].kind = *data++;
        dungeon_ground_items[entry_index].flags = *data++;
        dungeon_ground_items[entry_index].amount = *data++;
        dungeon_ground_item_positions[entry_index].sprite_source_word = get_item_sprite_source(&dungeon_ground_items[entry_index]);
        entry_index++;
    }
    while (entry_index < GROUND_ITEM_COUNT) {
        dungeon_ground_items[entry_index].kind = ITEM_KIND_NONE;
        dungeon_ground_items[entry_index].subtype = 0;
        entry_index++;
    }

    data += 2;
    entry_index = 0;
    while ((x_or_marker = *data) != 0) {
        if (x_or_marker == FLOOR_LIST_COMPLETE) {
            floor_loaded_content_flags[0] |= FLOOR_OBJECTS_COMPLETE;
            data += 6;
            break;
        }
        data++;
        dungeon_floor_object_positions[entry_index].x = x_or_marker;
        dungeon_floor_object_positions[entry_index].y = *data++;
        floor_objects[entry_index].subtype = *data++;
        floor_objects[entry_index].kind = *data++;
        floor_objects[entry_index].flags = *data++;
        floor_objects[entry_index].amount = *data++;
        /* The fixed floors have one trap, whose picture is a part: the table word is its address. */
        dungeon_floor_object_positions[entry_index].sprite_source = floor_object_sprite_sources[floor_objects[entry_index].subtype].part;
        set_tile_flags_or_count_occupant(dungeon_floor_object_positions[entry_index].x,
                             dungeon_floor_object_positions[entry_index].y,
                             TILE_HAS_OBJECT);
        entry_index++;
    }

    data += 2;
    while (*data != 0) {
        dungeon_floor_flags |= FLOOR_NO_SPAWNS;
        dungeon_floor_object_positions[entry_index].x = *data++;
        dungeon_floor_object_positions[entry_index].y = *data++;
        floor_objects[entry_index].subtype = *data++;
        floor_objects[entry_index].kind = *data++;
        floor_objects[entry_index].flags = *data++;
        floor_objects[entry_index].amount = *data++;
        entry_index++;
    }
    data += 2;
    while (entry_index < FLOOR_OBJECT_COUNT) {
        floor_objects[entry_index].kind = ITEM_KIND_NONE;
        floor_objects[entry_index].subtype = 0;
        entry_index++;
    }

    decompress_lz(data, generation_cells);
    for (entry_index = 0; dungeon_ground_items[entry_index].kind != ITEM_KIND_NONE; entry_index++) {
        placed_record = &dungeon_ground_item_positions[entry_index];
        map_value = get_tile_base_height_at_coordinates(tile_origin(placed_record->x), tile_origin(placed_record->y));
        placed_record->ground_height = map_value;
        placed_record->height = map_value;
    }
}

/* Seeds floor generation, loads a fixed or random layout, and places elevators and border tiles. */
void build_dungeon_floor(void) {
    GameWork *xor_base;
    u16 entry_flags;
    ActionLog *log;
    FloorTrackConfiguration *track;
    s32 value;
    s32 track_no;
    struct CdReadCommand *variant_descriptor;
    s32 i;

    log = &GAME_STATE->log;
    entry_flags = log->head.flags;
    xor_base = &g_game_work;

    if (entry_flags & LOG_RESTORE) {
        u32 r;
        u16 fl;

        restore_dungeon_random_seed(log->head.seed);
        r = generate_random_value();
        log->head.repeat = 0;
        log->head.cursor = 0;
        log->head.write_index = 0;
        log->head.seed += r & 0xFFFF;
        floor_generation_state.seed = log->head.seed;
        fl = log->head.flags;
        floor_generation_state.floor_number = GAME_STATE->dungeon_floor;
        fl &= ~(LOG_RESTORE | LOG_PLAYBACK);
        log->head.flags = fl;
        bind_view_triplet_source(&view_reference_entity);
        bzero(GAME_STATE->log.entries, 0x2000);
    } else if (entry_flags & LOG_PLAYBACK) {
        log->head.repeat = 0;
        log->head.cursor = 0;
        floor_generation_state.seed = log->head.seed;
        floor_generation_state.floor_number = GAME_STATE->dungeon_floor;
        bind_view_triplet_source(&view_reference_entity);
    } else {
        u32 hi;

        log->head.flags = 0;
        value = rand();
        hi = rand();
        log->head.repeat = 0;
        log->head.write_index = 0;
        log->entries[0].action = 0;
        log->entries[0].payload = 0;
        log->head.seed = floor_generation_state.seed = (value | (hi << 16)) ^ xor_base->frame_counter;
        bind_view_triplet_source(&view_reference_entity);
        bzero(GAME_STATE->log.entries, 0x2000);
    }

    srand(floor_generation_state.seed);
    restore_dungeon_random_seed(floor_generation_state.seed);
    store_random_nibble();
    runtime_dispatch_state.entry_flags = 0;
    floor_loaded_content_flags[0] = 0;
    clear_dungeon_object_entries();
    clear_dungeon_ground_items();

    for (i = 3; i >= 0; i--) {
        dungeon_floor_marker_entries[i].kind = 0;
    }

    if (GAME_STATE->dungeon_floor >= 100) {
        GAME_STATE->dungeon_floor = 99;
    }

    track_no = setup_dungeon_floor_encounters();
    if (track_no != 0) {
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
            create_circular_segment_object(floor_resource_variant % 24 + 3);
            variant_descriptor = floor_variant_resource_descriptors[floor_resource_variant % 24];
        } else {
            s32 random_remainder;

            random_remainder = generate_random_value() & 0xFFFF;
            random_remainder %= 24;
            create_circular_segment_object((s16)(random_remainder + 3));
            variant_descriptor = floor_variant_resource_descriptors[random_remainder];
        }

        file_load_com(variant_descriptor);
        dungeon_floor_flags |= FLOOR_CAN_FLATTEN;
        runtime_load_packed_resource_chunks(0x29, floor_resource_buffer);
        create_wrapped_texture_scroll(2);

        do {
            clear_generation_cell_grid();
            clear_generation_region_entries();
        } while (generate_floor_layout() != 0 || floor_generation_state.room_count == 0);

    }
    apply_tile_kind_flags_across_map();
    if (floor_layout_loaded == 0) {
        place_random_floor_elevators();
    }
    initialize_grid_border_cells();
}


/* Selects floor events and sound resources, loads spawn tables, and sets special encounter records. */
s32 setup_dungeon_floor_encounters(void)
{
    s32 floor_event;
    s32 skip_floor_setup;
    s32 state;
    s32 floor_group;
    s32 encounter_status;
    DungeonFloorGenerationState *floor_data;
    s32 final_floor;
    s32 monster_id;
    s32 level;
    u8 *base;

    floor_event = 0;
    skip_floor_setup = 0;
    state = GAME_STATE->tower_entry_count;
    if (state == 1) {
        if (current_dungeon_floor < 2) {
            GAME_STATE->dungeon_mode_state = state;
            mark_carried_kewne_as_first_visit();
        } else if (GAME_STATE->dungeon_mode_state == state) {
            GAME_STATE->dungeon_mode_state = DUNGEON_MODE_STORY;
        }
    }

    state = current_scene;
    switch (state) {
    case SCENE_DEMO_FLOOR_1:
    case SCENE_DEMO_FLOOR_2:
    case SCENE_DEMO_FLOOR_3:
    case SCENE_DEMO_FLOOR_4:
        floor_event = 0;
        break;
    default:
        state = GAME_STATE->dungeon_mode_state;
        if (state == DUNGEON_MODE_STORY) {
            floor_group = current_dungeon_floor / 5;
            if (current_dungeon_floor >= DUNGEON_TOP_FLOOR) {
                skip_floor_setup = 1;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            }

            if (current_dungeon_floor == DUNGEON_TOP_FLOOR) {
                floor_event = 1;
                if (test_resident_bit(F_end_ending) != 0) {
                    floor_group = 7;
                } else {
                    floor_group = -1;
                    hold_active_actor_for_scene();
                }
                skip_floor_setup = 1;
            } else if (current_dungeon_floor < 2) {
                floor_event = (generate_random_value() & 3) + 3;
            } else if (current_dungeon_floor == 2 && GAME_STATE->tower_entry_count != 1) {
                floor_event = 2;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            } else if (current_dungeon_floor == 0x1F && test_resident_bit(F_veldil_dungeon_deatta) == 0) {
                dungeon_floor_object_positions[0].x = 1;
                dungeon_floor_object_positions[0].y = 1;
                floor_objects[0].subtype = MONSTER_BELDO;
                floor_objects[0].kind = ITEM_KIND_FAMILIAR;
                floor_objects[0].flags = 0;
                floor_objects[0].amount = 0x63;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
            }

            if (floor_group >= 0) {
                encounter_status = load_sound_stream_into_alternate_buffer(floor_group + 1, 1, 1);
                if (encounter_status == 0) {
                    scene_music_hold = 0;
                }
                if (scene_music_hold == 0) {
                    fade_sequence_and_wait_until_idle();
                    scene_music_hold = 1;
                    SD_Call(AUDIO_PLAY_SEQUENCE);
                    drain_audio_commands_and_service_channels();
                }
                if (encounter_status == 0) {
                    load_sound_stream_into_alternate_buffer(0, 1, 0);
                }
            } else {
                load_sound_stream_into_alternate_buffer(0, 1, 0);
                load_sound_stream_into_alternate_buffer(0x29, 1, 1);
                SD_Call(AUDIO_PLAY_SEQUENCE);
                drain_audio_commands_and_service_channels();
                load_and_upload_sprite_resource(MONSTER_BELDO_LARGE);
            }

            if (skip_floor_setup == 0) {
                load_floor_spawn_tables(current_dungeon_floor);
            }
        } else {
            skip_floor_setup = 1;
            if (state == DUNGEON_MODE_FIRST_VISIT) {
                floor_event = 9;
                dungeon_floor_flags |= FLOOR_NO_SPAWNS;
                load_sound_stream_into_alternate_buffer(1, 1, 1);
                SD_Call(AUDIO_PLAY_SEQUENCE);
                drain_audio_commands_and_service_channels();
                load_sound_stream_into_alternate_buffer(0, 1, 0);
            } else if (state == DUNGEON_MODE_SECOND_TOWER) {
                s32 level_bonus;
                u8 *even_ids_3;
                u8 *odd_ids_3;
                DungeonGlobalStatus *ds_3;
                s32 level_bonus_2;
                u8 *even_ids_2;
                u8 *odd_ids_2;
                DungeonGlobalStatus *ds_2;
                s32 i_m;
                floor_group = generate_random_value() & 7;
                encounter_status = load_sound_stream_into_alternate_buffer(floor_group + 1, 1, 1);
                if (encounter_status == 0) {
                    fade_sequence_and_wait_until_idle();
                    SD_Call(AUDIO_PLAY_SEQUENCE);
                    drain_audio_commands_and_service_channels();
                    load_sound_stream_into_alternate_buffer(0, 1, 0);
                }

                floor_data = &floor_generation_state;
                if (floor_data->floor_number == 1) {
                    u8 *even_ids;
                    u8 *odd_ids;
                    DungeonGlobalStatus *ds;
                    u8 *even_ids_4;
                    u8 *odd_ids_4;
                    s32 i;


                    monster_id = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
                    level = floor_data->floor_number + (generate_random_value() & 1);
                    if (level >= 100) {
                        level = 99;
                    }
                    i = 0;
                    ds = &g_dungeon_status;
                    base = &floor_species_pool[0];
                    even_ids = base;
                    odd_ids = even_ids + 1;
                    do {
                        ds->monster_spawn_table[i].species = monster_id;
                        ds->monster_spawn_table[i].level = level;
                        i++;
                        *odd_ids = monster_id;
                        *even_ids = monster_id;
                        even_ids += 2;
                        odd_ids += 2;
                    } while (i < 4);

                    monster_id = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
                    level = current_dungeon_floor + (generate_random_value() & 1);
                    if (level >= 100) {
                        level = 99;
                    }
                    i = 0;
                    ds = &g_dungeon_status;
                    base = &floor_species_pool[8];
                    even_ids_4 = base;
                    odd_ids_4 = even_ids_4 + 1;
                    do {
                        ds->monster_spawn_table[i + 4].species = monster_id;
                        ds->monster_spawn_table[i + 4].level = level;
                        i++;
                        *odd_ids_4 = monster_id;
                        *even_ids_4 = monster_id;
                        even_ids_4 += 2;
                        odd_ids_4 += 2;
                    } while (i < 4);
                } else {
                    __builtin_memcpy(g_dungeon_status.monster_spawn_table, g_dungeon_status.monster_spawn_table + 8, 16);
                    __builtin_memcpy(floor_species_pool, &floor_species_pool[16], 16);
                }

                monster_id = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
                level_bonus = generate_random_value() & 1;
                i_m = 0;
                base = &g_dungeon_status;
                ds_3 = base;
                final_floor = (s32)((u8 (*)[8])floor_species_pool)[2];
                even_ids_3 = (u8 *)final_floor;
                odd_ids_3 = even_ids_3 + 1;
                final_floor = current_dungeon_floor;
                level = final_floor + level_bonus;
                do {
                    ds_3->monster_spawn_table[i_m + 8].species = monster_id;
                    ds_3->monster_spawn_table[i_m + 8].level = level;
                    i_m++;
                    *odd_ids_3 = monster_id;
                    *even_ids_3 = monster_id;
                    even_ids_3 += 2;
                    odd_ids_3 += 2;
                } while (i_m < 4);

                monster_id = random_dungeon_range_16(MONSTER_DRAGON, MONSTER_MAXIMUM);
                level_bonus_2 = generate_random_value() & 1;
                i_m = 0;
                ds_2 = &g_dungeon_status;
                final_floor = (s32)((u8 (*)[8])floor_species_pool)[3];
                even_ids_2 = (u8 *)final_floor;
                odd_ids_2 = even_ids_2 + 1;
                final_floor = current_dungeon_floor;
                level = final_floor + level_bonus_2;
                do {
                    ds_2->monster_spawn_table[i_m + 12].species = monster_id;
                    ds_2->monster_spawn_table[i_m + 12].level = level;
                    i_m++;
                    *odd_ids_2 = monster_id;
                    *even_ids_2 = monster_id;
                    even_ids_2 += 2;
                    odd_ids_2 += 2;
                } while (i_m < 4);
            }
        }
    }

    final_floor = current_dungeon_floor;
    GAME_STATE->dungeon_floor = final_floor;
    return floor_event;
}

/* Loads the floor's monster spawn tables and terrain resource variant from CD. */
void load_floor_spawn_tables(s16 resource_index)
{
    CdReadCommand request;

    pack_tagged_resource_descriptor(1, &dungeon_resource_buffer, &request, resource_index + DISC_FLOOR_MONSTERS);
    Control_CD(CdlReadN, &request, 0);
    drain_cd_command_queue();
    __builtin_memcpy(g_dungeon_status.monster_spawn_table, dungeon_resource_buffer.spawn_tables.spawn_table, 0x20);
    __builtin_memcpy(floor_species_pool, dungeon_resource_buffer.spawn_tables.species_pool, 0x20);
    floor_resource_variant = dungeon_resource_buffer.spawn_tables.generation_track_variant;
}

/* The familiar Kewne in the first familiar slot becomes the guide of the first visit. */
void mark_carried_kewne_as_first_visit(void)
{
    s8 index = GAME_STATE->carry.familiar_items[0];
    DungeonItemEntry *item;

    if (index >= 0) {
        item = &GAME_STATE->carry.items[index];
        if (item->subtype == MONSTER_KEWNE) {
            item->subtype = MONSTER_KEWNE_FIRST_VISIT;
        }
    }
}

/* Loads a sound resource into the alternate buffer and optionally starts its sound set. */
s32 load_sound_stream_into_alternate_buffer(s16 object_index, s16 mode, s16 activate) {
    s32 activate_tail_test;
    u16 saved_index = 0;
    s16 activate_tail = activate;
    s32 object_offset = object_index << 16;
    floor_generate_isolated_80286684_Object **objects = sound_stream_resource_entries;
    floor_generate_isolated_80286684_Object **slot =
        &objects[object_offset >> 16];
    floor_generate_isolated_80286684_Object **buffers = sound_stream_buffer_entries;
    s16 buffer_index;
    floor_generate_isolated_80286684_Object *requested_object;
    floor_generate_isolated_80286684_Object *header_object;
    floor_generate_isolated_80286684_Object *load_object;
    u32 header;
    u32 buffer_addr;
    if (*slot == buffers[sound_stream_buffer_index]) {
        return 1;
    }

    if (load_dungeon_sound_effect_bank(1) != 0) {
        audio_load_sound_effect_bank(0xC);
    }
    buffer_addr = activate << 16;
    if (buffer_addr == 0) {
        saved_index = sound_stream_buffer_index;
    }

    buffer_index = sound_stream_buffer_index;
    requested_object = *slot;
    buffer_index ^= 1;
    sound_stream_buffer_index = buffer_index;
    if (requested_object != buffers[buffer_index]) {
        if (loaded_sound_set_index != mode) {
            fade_sequence_and_wait_until_idle();
        }

        header_object = *slot;
        header_object->sectors_and_destination &= 0xFF800000;
        load_object = *slot;
        header = load_object->sectors_and_destination;
        if (sound_stream_buffer_index != 0) {
            buffer_addr = (u32)sound_stream_secondary_marker_address & 0x007FFFFF;
        } else {
            buffer_addr = (u32)sound_stream_primary_marker_address & 0x007FFFFF;
        }
        header |= buffer_addr;
        buffer_addr = header;
        {
            floor_generate_isolated_80286684_Object **reload_slot;
            s32 reload_left;
            floor_generate_isolated_80286684_Object **reload_objects;
            s16 cd_command = CdlReadN;
            reload_left = object_index << 16;
            load_object->sectors_and_destination = buffer_addr;
            reload_objects = sound_stream_resource_entries;
            reload_slot = &reload_objects[reload_left >> 16];
            Control_CD(cd_command, *reload_slot, 0);
            sound_stream_buffer_entries[sound_stream_buffer_index] = *reload_slot;
            drain_cd_command_queue();
        }
    }

    load_sound_set(mode);
    activate_tail_test =
        activate_tail << 16;
    if (activate_tail_test != 0) {
        s32 sound_command = 0x21;
        if (sound_stream_buffer_index != 0) {
            sound_command = 0x22;
        }
        SD_Call(sound_command);
        return 0;
    }

    sound_stream_buffer_index = saved_index;
    return 0;
}

/* Load the dungeon sound-effect bank (header and body reads) when its slot is stale, then wait for its channel. */
s16 load_dungeon_sound_effect_bank(s16 resource_index) {
    s16 slot_index;
    s32 resource_id;
    u8 *loaded_id;
    SoundEffectBankDescriptor *resource;
    void *cd_data;

    resource = &sound_effect_bank_descriptors[resource_index];
    slot_index = resource->bank_slot - 1;
    loaded_id = &sound_effect_loaded_record_ids[slot_index];
    resource_id = resource_index + 1;
    if (*loaded_id == resource_id) {
        return 0;
    }
    SD_Call(AUDIO_STOP_EFFECTS);
    drain_audio_commands_and_service_channels();
    *loaded_id = resource_index + 1;
    DrawSync(0);
    VSync(0);
    cd_data = resource->header_read;
    gpu_scratch_write_pointer = gpu_scratch_buffer_base;
    Control_CD(CdlReadN, cd_data, 0);
    Control_CD(CdlReadN, resource->body_read, 0);
    drain_cd_command_queue();
    set_sound_payload_slot(gpu_scratch_buffer_base);
    SD_Call(((2 << slot_index) | 0x10) & 0xFFFF);
    drain_audio_commands_and_service_channels();
    do {
    } while (is_sound_bank_loaded(resource->bank_slot) != 1);
    return 1;
}

/* Adds the marker at tile (8, 8) on floor 2 when the saved flag and matching entry allow it. */
s32 try_add_second_tower_entry(s16 entry_index) {
    DungeonFloorMarker *entry;
    DungeonFloorMarker *entries;

    if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_STORY) {
        if (current_dungeon_floor == 2) {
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
    MapGrid *state;
    DungeonGenerationCell *cells;
    s32 row;
    s32 column;

    state = &g_game_work.map;
    cells = generation_cells;
    for (row = 1; row < 0x3F; row++) {
        for (column = 1; column < 0x3F; column++) {
            if (cells[column + (row << state->shiftX)].kind == 0) {
                cells[column + (row << state->shiftX)].height = value;
            }
        }
    }
}

/* Builds random rooms and connecting corridors, returning 1 when a corridor requires a retry. */
s16 generate_floor_layout(void)
{
    s8 flags[16];
    u32 conn[16]; /* four bytes per room, the exits left on each side */
    s16 to_dir;
    s16 ox;
    s16 oy;
    s32 tries;
    DungeonFloorGenerationState *state;
    u8 *exit_slot;
    u8 *sides;
    int full_height;
    s32 j;
    s32 i;
    s32 k;
    s32 from_room;
    s32 n;
    s32 slot_count;
    s32 next;
    s32 side_base;
    s32 rnd;
    s32 direction;
    u8 *exits;
    MapGrid *grid;
    DungeonRoom *rooms;
    s32 from_dir;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;

    grid = &g_game_work.map;
    j = 0;
    tries = 1024;
    rnd = generate_random_value();
    if ((rnd & 0x7F) == 0) {
        generation_room_columns = 2;
    } else if ((rnd & 0x1F) == 0) {
        generation_room_columns = 3;
    } else {
        generation_room_columns = 4;
    }
    rnd = generate_random_value();
    if ((rnd & 0x7F) == 0) {
        generation_room_rows = 2;
    } else if ((rnd & 0x1F) == 0) {
        generation_room_rows = 3;
    } else {
        generation_room_rows = 4;
    }
    for (i = 32; i > 0; i--) {
        generation_room_link_pairs[i].to_room = 0;
        generation_room_link_pairs[i].from_room = 0;
    }

    generation_room_link_count[0] = 0;
    if (((s16) random_dungeon_range_16(0, 512)) < 2) {
        j = 1;
    } else {
        oy = (generation_room_rows * generation_room_columns) - 1;
        k = 0;
        while (oy >= 0) {
            flags[k] = (generate_random_value() & 3) != 0;
            oy--;
            conn[k] = 0;
            k++;
        }

        for (oy = 0; oy < generation_room_rows; oy++) {
            for (ox = 0; ox < generation_room_columns; ox++) {
                k = (oy * generation_room_columns) + ox;
                if (flags[k] > 0) {
                    s16 rx;
                    s16 ry;
                    s16 width;
                    s16 height;

                    rx = random_dungeon_range_16(0, (((64 / generation_room_columns) / 2) - 1) & 0xFFFF) + (ox * (64 / generation_room_columns));
                    ry = random_dungeon_range_16(0, (((64 / generation_room_rows) / 2) - 1) & 0xFFFF) + (oy * (64 / generation_room_rows));
                    width = random_dungeon_range_16(0, (((64 / generation_room_columns) / 2) - 1) & 0xFFFF);
                    height = random_dungeon_range_16(0, (((64 / generation_room_rows) / 2) - 1) & 0xFFFF) + 5;
                    if (height < 5) {
                        height = 5;
                    }
                    x0 = (s16) (rx - 2);
                    y0 = (s16) (ry - 2);
                    x1 = (s16) (width + 9);
                    y1 = (s16) (height + 4);
                    if (find_first_nonzero_rectangle_field(x0, y0, x1, y1) == 0) {
                        dungeon_rooms[k].active = 1;
                        fill_generation_cell_marks(x0, y0, x1, y1, k + 1);
                        dungeon_rooms[k].x = rx + 1;
                        dungeon_rooms[k].y = ry + 1;
                        dungeon_rooms[k].w = width + 3;
                        dungeon_rooms[k].h = height - 2;
                        dungeon_rooms[k].base_height = generate_random_value() & 0x60;
                        j++;
                        flags[k] = 2;
                        conn[k] += 0x01010101;
                    } else {
                        s32 sy;
                        s32 sx;
                        flags[k] = 0;
                        sx = ((ox * (64 / generation_room_columns)) + (generate_random_value() & 7)) + 6;
                        sy = (oy * (64 / generation_room_rows)) + (generate_random_value() & 7);
                        sy += 6;
                        dungeon_rooms[k].x = sx;
                        dungeon_rooms[k].y = sy;
                        generation_cells[((s16) sy << grid->shiftX) + ((s16) sx)].height =
                            generate_random_value() & 0x60;
                    }
                } else {
                    s32 sy;
                    s32 sx;
                    sx = ((ox * (64 / generation_room_columns)) + (generate_random_value() & 7)) + 6;
                    sy = (oy * (64 / generation_room_rows)) + (generate_random_value() & 7);
                    sy += 6;
                    dungeon_rooms[k].x = sx;
                    dungeon_rooms[k].y = sy;
                    generation_cells[((s16) sy << grid->shiftX) + ((s16) sx)].height =
                        generate_random_value() & 0x60;
                }
            }
        }
    }

    clear_dungeon_room_flags();
    state = &floor_generation_state;
    state->room_count = j;
    if ((s16) j < 2) {
        state->room_count = 1;
        dungeon_rooms[0].x = 2;
        dungeon_rooms[0].y = 2;
        full_height = 1 << grid->shiftY;
        dungeon_rooms[0].active = 1;
        dungeon_rooms[0].w = (1 << grid->shiftX) - 4;
        dungeon_rooms[0].h = full_height - 4;
        dungeon_rooms[0].base_height = generate_random_value() & 0x60;
        generate_room_until_connected(&dungeon_rooms[0], 0);
    } else {
        for (oy = 0; oy < generation_room_rows; oy++) {
            for (ox = 0; ox < generation_room_columns; ox++) {
                k = (oy * generation_room_columns) + ox;
                if (dungeon_rooms[k].active != 0) {
                    generate_room_until_connected(&dungeon_rooms[k], k);
                }
            }
        }

        fill_inactive_interior_cells(CELL_HEIGHT_FILLED);
        k = (generate_random_value() & 0xFFFF) % (generation_room_rows * generation_room_columns);
        direction = generate_random_value() & 6;
        rooms = dungeon_rooms;
        while (1) {
            n = generation_room_rows * generation_room_columns;
            if (n <= 0) {
                break;
            }
            i = 0;
            do {
                if (!((flags[k] > 0) && (rooms[k].active != 0))) {
                    k++;
                    k = k % n;
                    i++;
                } else {
                    break;
                }
            } while (i < n);
            if (i >= (generation_room_rows * generation_room_columns)) {
                break;
            }
            i = 4;
            oy = k / generation_room_columns;
            ox = k % generation_room_columns;
            next = k;
            side_base = k * 4;
            exits = (u8 *)conn;
            sides = exits + side_base;
            from_room = (s16)k;
            do {
                from_dir = (s16)direction;
                exit_slot = &sides[(u32)(direction << 16) >> 17];
                if (*exit_slot != 0) {
                    to_dir = direction;
                    reset_generation_link_scratch();
                    next = search_outward_for_eligible_tile(&to_dir, ox, oy, flags, exits, 1, from_room);
                    if (next >= 0) {
                        u8 *other_sides;
                        s32 idx;
                        if (connect_rooms_with_corridor(from_dir, to_dir, from_room, next, flags) != 0) {
                            return 1;
                        }
                        other_sides = &exits[next * 4];
                        (*exit_slot)--;
                        other_sides[((to_dir + 4) & 7) >> 1]--;
                        x0 = (s32) generation_room_link_count;
                        idx = ((s16 *) x0)[0];
                        rooms[k].flags = 1;
                        rooms[next].flags = 1;
                        do {
                        } while (0);
                        n = (s32)generation_room_link_pairs;
                        do {
                            ((DungeonRoomLink *)n)[idx].from_room = k;
                        } while (0);
                        ((DungeonRoomLink *)n)[((s16 *) x0)[0]].to_room = next;
                        ((s16 *) x0)[0]++;
                        break;
                    }
                }
                i--;
                direction = (direction + 2) & 6;
            } while (i > 0);
            if (i <= 0) {
                n = generation_room_rows * generation_room_columns;
                j = (k + 1) % n;
                for (i = 0; i < n; i++) {
                    if ((rooms[j].flags != 0) && (flags[j] > 0)) {
                        break;
                    }
                    j++;
                    j = j % n;
                }

                next = j;
            } else {
                direction = ((u16) to_dir + 2) & 7;
                flags[k]--;
                if (flags[k] <= 0) {
                    flags[k] = -1;
                }
            }
            k = next;
            tries--;
            if (tries < 0) {
                i = (generation_room_rows * generation_room_columns) - 1;
                for (; i >= 0; i--) {
                    if ((rooms[i].flags == 0) && (rooms[i].active != 0)) {
                        clear_region_grid_rectangle(&rooms[i]);
                    }
                }
                break;
            }
        }
        generation_unflagged_room_count = 0;

        slot_count = generation_room_rows * generation_room_columns;
        for (i = 0; i < slot_count; i++) {
            if ((dungeon_rooms[i].flags == 0) && (dungeon_rooms[i].active != 0)) {
                generation_unflagged_room_count++;
            }
        }
    }
    compact_generation_regions();
    clear_generation_cell_masks();
    checker_floor_tiles_in_rooms();
    return 0;
}

/*
 * Clears four blocked-direction marks, resets the forward limit to the room-column count, and
 * clears both side-mark rows.
 */
void reset_generation_link_scratch(void) {
    s32 entry_index;

    generation_blocked_direction_marks[0] = generation_blocked_direction_marks[1] = generation_blocked_direction_marks[2] = generation_blocked_direction_marks[3] = 0;
    generation_search_forward_limit = generation_room_columns;

    for (entry_index = generation_room_columns - 1; entry_index >= 0; entry_index--) {
        s8 * entry = &generation_search_side_marks_alias[entry_index];

        entry[0] = 0;
        entry[4] = 0;
    }
}

/* C89 default promotions keep the public final argument a word while this
 * definition gives the filter its original signed-halfword view. */
/* Searches outward for an eligible unlinked room, updating direction and blocked-search limits, or
   returns -1. */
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
    u16 saved_filter;
    s32 forward_limit;
    s32 search_radius;
    s32 facing_high;
    s32 facing_offset;
    u16 tile_index_u16;
    s32 x;
    s32 y;
    s32 failures;
    s16 tile_index;
    s8 tile;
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

    saved_filter = filter_arg;

    if (((s16)x >= 0) && ((s16)x < generation_room_columns) && ((s16)y >= 0) &&
        ((s16)y < generation_room_rows) && (generation_blocked_direction_marks[facing_high >> 17] == 0)) {
        tile_index_u16 = x + (s16)y * generation_room_columns;
        tile_index = tile_index_u16;
        tile = tiles[tile_index];
        if (tile > 0) {
            if (has_generation_link_within_pair(tile_index, filter_arg) == 0) {
                return tile_index;
            }
            failures = 1;
        } else if (tile < 0) {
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
                    turn_dir = (forward_dir + generation_search_turn_offsets[side]) & 6;
                    turn_index = turn_dir;
                    next_x = start_x + x_steps_base[forward_index] * forward_steps
                    + x_steps_base[turn_index] * side_steps;
                    next_y = start_y + y_steps_base[forward_index] * forward_steps
                    + y_steps_base[turn_index] * side_steps;
                    if (((s16)next_x >= 0) && ((s16)next_x < generation_room_columns) &&
                        ((s16)next_y >= 0) && ((s16)next_y < generation_room_rows)) {
                        map_base = generation_search_side_marks_alias;
                        side_marks = map_base + side * 4;
                        blocked = side_marks + forward_steps;
                        if (*blocked == 0) {
                            tile_index_u16 = next_x + (s16)next_y * generation_room_columns;
                            tile_index = tile_index_u16;
                            map_base = tiles;
                            tile = map_base[tile_index];
                            if (tile == 0) {
                                continue;
                            }
                            if (tile > 0) {
                                if (has_generation_link_within_pair(tile_index, saved_filter) == 0) {
                                    *facing = turn_dir;
                                    return tile_index;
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
                             (s16)(saved_radius + 1), (s16)saved_filter);
    }
    return -1;
}

/* Reports whether the two room indices already appear together in the generation link list. */
s32 has_generation_link_within_pair(s16 value_a, s16 value_b)
{
    s32 pair_index;
    s32 first;
    s32 second;
    DungeonRoomLink *pairs;
    DungeonRoomLink *pair;
    u8 value;

    pair_index = generation_room_link_count[0] - 1;
    if (pair_index >= 0) {
        first = value_a;
        second = value_b;
        pairs = generation_room_link_pairs;
        pair = pairs + pair_index;
        do {
            value = pair->from_room;
            if (((value == first) || (value == second)) &&
                (((value = pair->to_room) == first) || (value == second))) {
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
    s16 join_x;
    s16 join_y;
    Fixed1616 main_height[1];
    s32 height_step[1];
    Fixed1616 side_height[1];
    s32 dest_x;
    s32 dest_y;
    s16 back_dir;
    DungeonRoom *src_room;
    s16 path_length;
    s16 saved_dir;
    DungeonRoom *dest_room;
    MapGrid *dungeon;
    DungeonGenerationCell *edge_cell;
    DungeonGenerationCell *inner_cell;
    s16 travel_dir;
    s16 entry_dir;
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
    pick_relative_room_edge_point((dest_dir + 4) & 6, &dest_offset_x, &dest_offset_y, dest_room);
    travel_dir = src_dir;
    saved_dir = src_dir;
    if (dungeon_rooms[src_idx].active) {
        append_generation_region_entry(src_idx, src_room->x + src_offset_x, src_room->y + src_offset_y, 0);
    }
    if (dungeon_rooms[dest_idx].active) {
        append_generation_region_entry(dest_idx, dest_room->x + dest_offset_x, dest_room->y + dest_offset_y, 0);
    }
    save_or_restore_random_seed(1);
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
            path_length += carve_corridor_and_count_steps(&start, &end, 1, &join_x, &join_y);
            start.x = start.x + dir_step_x[(travel_dir + 2) & 7];
            start.y = start.y + dir_step_y[(travel_dir + 2) & 7];
            end.x = end.x + dir_step_x[(dest_dir + 2) & 7];
            end.y = end.y + dir_step_y[(dest_dir + 2) & 7];
            join_x -= dir_step_x[travel_dir];
            join_y -= dir_step_y[travel_dir];
            carve_corridor_and_count_steps(&start, &end, 0, &join_x, &join_y);
            break;
        }
        room_idx = cursor_y * generation_room_columns + cursor_x;
        room_marks[room_idx] = 2;
        end.x = dungeon_rooms[room_idx].x;
        end.y = dungeon_rooms[room_idx].y;
        path_length += carve_corridor_and_count_steps(&start, &end, 1, &join_x, &join_y);
        side_start = start;
        side_start.x = side_start.x + dir_step_x[(travel_dir + 2) & 7];
        side_start.y = side_start.y + dir_step_y[(travel_dir + 2) & 7];
        join_x -= dir_step_x[travel_dir];
        join_y -= dir_step_y[travel_dir];
        carve_corridor_and_count_steps(&side_start, &end, 0, &join_x, &join_y);
        start.x = end.x;
        start.y = end.y;
        if (dir_step_x[travel_dir] != 0) {
            if (cursor_x == dest_grid_x) {
                start.dir = ((u32)calculate_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) & 6;
            }
        } else {
            if (cursor_y == dest_grid_y) {
                start.dir = ((u32)calculate_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) & 6;
            }
        }
        cursor_x += dir_step_x[start.dir];
        cursor_y += dir_step_y[start.dir];
        travel_dir = start.dir;
    }

    travel_dir = saved_dir;
    back_dir = (travel_dir + 4) & 7;
    src_x = src_room->x + src_offset_x;
    src_y = src_room->y + src_offset_y;
    edge_cell = &generation_cells[(src_y << dungeon->shiftX) + src_x];
    inner_cell = &generation_cells[((src_y + dir_step_y[back_dir]) << dungeon->shiftX) + src_x + dir_step_x[back_dir]];
    dest_x = dest_room->x + dest_offset_x;
    dest_y = dest_room->y + dest_offset_y;
    if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
        edge_cell->kind = (inner_cell->flags >> 1) + (travel_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
        edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
            edge_cell->height += HOLE_DEPTH;
        }
    }
    if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
    } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        inner_cell->height += HOLE_DEPTH;
    }

    cursor_x = src_x + dir_step_x[(travel_dir + 2) & 7];
    cursor_y = src_y + dir_step_y[(travel_dir + 2) & 7];
    edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
    inner_cell = &generation_cells[((cursor_y + dir_step_y[back_dir]) << dungeon->shiftX) + cursor_x + dir_step_x[back_dir]];
    if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
        edge_cell->kind = (inner_cell->flags >> 1) + (travel_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
        edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
            edge_cell->height += HOLE_DEPTH;
        }
    }
    if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
    } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
        inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        inner_cell->height += HOLE_DEPTH;
    }

    if (dungeon_rooms[dest_idx].active) {
        back_dir = dest_dir;
        cursor_x = dest_x;
        cursor_y = dest_y;
        edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        cursor_x += dir_step_x[dest_dir];
        cursor_y += dir_step_y[dest_dir];
        inner_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        entry_dir = (dest_dir + 4) & 6;
        if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
            edge_cell->kind = (inner_cell->flags >> 1) + (entry_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
            edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
            if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
                edge_cell->height += HOLE_DEPTH;
            }
        }
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
            inner_cell->kind = inner_cell->flags + (entry_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
            inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
            inner_cell->height += HOLE_DEPTH;
        }

        cursor_x = dest_x + dir_step_x[(entry_dir - 2) & 7];
        cursor_y = dest_y + dir_step_y[(entry_dir - 2) & 7];
        edge_cell = &generation_cells[(cursor_y << dungeon->shiftX) + cursor_x];
        inner_cell = &generation_cells[((cursor_y + dir_step_y[back_dir]) << dungeon->shiftX) + cursor_x + dir_step_x[back_dir]];
        if (is_value_within_inclusive_bounds(edge_cell->kind, CELL_KIND_ROOM_EDGE_RIGHT, CELL_KIND_ROOM_EDGE_TOP)) {
            edge_cell->kind = (inner_cell->flags >> 1) + (entry_dir / 2) * (FLOOR_STEP_COUNT / 2) + CELL_KIND_EDGE_EXIT;
            edge_cell->height = inner_cell->height - ((inner_cell->flags & 1) << 5);
            if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
                edge_cell->height += HOLE_DEPTH;
            }
        }
        if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_FLOOR, CELL_KIND_FLOOR_LAST)) {
            inner_cell->kind = inner_cell->flags + (entry_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
        } else if (is_value_within_inclusive_bounds(inner_cell->kind, CELL_KIND_HOLE, CELL_KIND_HOLE_LAST)) {
            inner_cell->kind = inner_cell->flags + (travel_dir / 2) * FLOOR_STEP_COUNT + CELL_KIND_FLOOR_EXIT;
            inner_cell->height += HOLE_DEPTH;
        }
    }

    save_or_restore_random_seed(0);
    travel_dir = saved_dir;
    if (dungeon_rooms[src_idx].active) {
        src_height = generation_cells[((src_room->y + src_offset_y) << dungeon->shiftX) + src_room->x + src_offset_x].height;
    } else {
        src_height = generation_cells[(src_room->y << dungeon->shiftX) + src_room->x].height;
    }
    if (dungeon_rooms[dest_idx].active) {
        dest_height = generation_cells[((dest_room->y + dest_offset_y) << dungeon->shiftX) + dest_room->x
            + dest_offset_x].height;
    } else {
        dest_height = generation_cells[(dest_room->y << dungeon->shiftX) + dest_room->x].height;
    }
    if (path_length == 0) {
        path_length = 1;
    }
    height_delta = dest_height - src_height;
    height_gap = __builtin_abs(height_delta);
    if ((height_gap + 31) / 32 > path_length) {
failed:
        return 1;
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
            if (carve_corridor_toward_destination(&start, &end, 1, &join_x, &join_y, main_height, height_step) < 0) {
                return 1;
            }
            start.x = start.x + dir_step_x[(travel_dir + 2) & 7];
            start.y = start.y + dir_step_y[(travel_dir + 2) & 7];
            end.x = end.x + dir_step_x[(dest_dir + 2) & 7];
            end.y = end.y + dir_step_y[(dest_dir + 2) & 7];
            join_x -= dir_step_x[travel_dir];
            join_y -= dir_step_y[travel_dir];
            if (carve_corridor_toward_destination(&start, &end, 0, &join_x, &join_y, side_height, height_step) < 0) {
                goto failed;
            }
            break;
        }
        room_idx = cursor_y * generation_room_columns + cursor_x;
        room_marks[room_idx] = 2;
        end.x = dungeon_rooms[room_idx].x;
        end.y = dungeon_rooms[room_idx].y;
        if (carve_corridor_toward_destination(&start, &end, 1, &join_x, &join_y, main_height, height_step) < 0) {
            return 1;
        }
        side_start = start;
        side_start.x = side_start.x + dir_step_x[(travel_dir + 2) & 7];
        side_start.y = side_start.y + dir_step_y[(travel_dir + 2) & 7];
        join_x -= dir_step_x[travel_dir];
        join_y -= dir_step_y[travel_dir];
        if (carve_corridor_toward_destination(&side_start, &end, 0, &join_x, &join_y, side_height, height_step) < 0) {
            return 1;
        }
        start.x = end.x;
        start.y = end.y;
        if (dir_step_x[travel_dir] != 0) {
            if (cursor_x == dest_grid_x) {
                start.dir = ((u32)calculate_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) & 6;
            }
        } else {
            if (cursor_y == dest_grid_y) {
                start.dir = ((u32)calculate_planar_heading(cursor_x, cursor_y, dest_grid_x, dest_grid_y) >> DIRECTION_SHIFT) & 6;
            }
        }
        cursor_x += dir_step_x[start.dir];
        cursor_y += dir_step_y[start.dir];
        travel_dir = start.dir;
    }
    return 0;
}

/* Chooses or reuses corridor bends, marks its route, and returns the number of steps. */
s32 carve_corridor_and_count_steps(CorridorEndpoint *start, CorridorEndpoint *dest, s16 rnd, s16 *outX, s16 *outY) {
    s16 count;
    s16 cx;
    s16 cy;
    s32 dir;
    s16 dstX;
    s16 dstY;
    s16 dirSlot;
    s16 rangeX;
    s16 rangeY;
    s16 wx;
    s16 wy;
    s32 delta;
    s32 current_x;
    s32 icy;
    GameWork *gw;
    MapGrid *st;

    count = 0;
    cy = start->y;
    cx = start->x;
    current_x = cx;
    delta = dest->x;
    delta -= current_x;
    dir = (u16)start->dir;
    delta = __builtin_abs(delta);
    rangeX = delta - 4;
    gw = &g_game_work;
    dirSlot = dir;
    dstY = dest->y;
    st = &gw->map;
    dstX = dest->x;
    if (rangeX <= 0) {
        rangeX = 1;
    }
    wx = rangeX;
    if (wx >= 5) {
        wx = 4;
    }
    rangeX -= wx;
    if (rangeX <= 0) {
        rangeX = 1;
    }

    icy = dstY;
    rangeY = __builtin_abs(icy - cy) - 4;
    if (rangeY <= 0) {
        rangeY = 1;
    }
    wy = rangeY;
    if (wy >= 5) {
        wy = 4;
    }
    rangeY -= wy;
    if (rangeY <= 0) {
        rangeY = 1;
    }

    if (rnd != 0) {
        s16 rr;

        rr = (u16)generate_random_value() % rangeX;
        *outX = rr;
        wx = cx + rr * dir_step_x[(s16)dir] + dir_step_x[(s16)dir] * wx;
        rr = (u16)generate_random_value() % rangeY;
        *outY = rr;
        wy = cy + rr * dir_step_y[(s16)dir] + dir_step_y[(s16)dir] * wy;
    } else {
        wx = cx + *outX * dir_step_x[(s16)dir] + dir_step_x[(s16)dir] * wx;
        wy = cy + *outY * dir_step_y[(s16)dir] + dir_step_y[(s16)dir] * wy;
    }

    for (;;) {
        s32 ix;
        s32 iy;

        iy = cy;
        ix = cx;
        generation_cells[(iy << st->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
        generation_cells[(iy << st->shiftX) + ix].flags = 1;
        if (ix == wx && iy == wy) {
            break;
        }
        count++;
        cx += dir_step_x[(s16)dir];
        cy += dir_step_y[(s16)dir];
    }

    if (wx != dstX || wy != dstY) {
        if (dir_step_x[dirSlot] != 0) {
            wy = dstY;
        } else {
            wx = dstX;
        }
        delta = calculate_planar_heading(cx, cy, wx, wy);
        for (;;) {
            s32 ix;
            s32 iy;

            iy = cy;
            ix = cx;
            generation_cells[(iy << st->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
            generation_cells[(iy << st->shiftX) + ix].flags = 1;
            if (ix == wx && iy == wy) {
                break;
            }
            count++;
            cx += dir_step_x[((u32)delta >> DIRECTION_SHIFT) & 6];
            cy += dir_step_y[((u32)delta >> DIRECTION_SHIFT) & 6];
        }
    }

    if (wx != dstX || wy != dstY) {
        delta = calculate_planar_heading(cx, cy, dstX, dstY);
        for (;;) {
            s32 ix;
            s32 iy;

            iy = cy;
            ix = cx;
            generation_cells[(iy << st->shiftX) + ix].kind = CELL_KIND_CORRIDOR;
            generation_cells[(iy << st->shiftX) + ix].flags = 1;
            if (ix == dstX && iy == dstY) {
                break;
            }
            count++;
            cx += dir_step_x[((u32)delta >> DIRECTION_SHIFT) & 6];
            cy += dir_step_y[((u32)delta >> DIRECTION_SHIFT) & 6];
        }
    }
    return count;
}

/* Writes stepped corridor heights along the route, returning -1 for a height mismatch over 32. */
s16 carve_corridor_toward_destination(CorridorEndpoint *start, CorridorEndpoint *dest, s16 rnd, s16 *out_x, s16 *out_y,
                  Fixed1616 *walker, s32 *cost) {
    s16 count;
    s16 cx;
    s16 cy;
    s16 dir;
    s16 dst_x;
    s16 dst_y;
    s16 dir_slot;
    s16 range_x;
    s16 range_y;
    s16 wx;
    s16 wy;
    s32 delta;
    s32 idy;
    GameWork *gw;
    MapGrid *st;
    u32 r;

    count = 0;
    cy = start->y;
    cx = start->x;
    delta = dest->x;
    delta -= cx;
    dir = start->dir;
    delta = abs(delta);
    range_x = delta - 4;
    gw = &g_game_work;
    dir_slot = dir;
    dst_y = dest->y;
    dst_x = dest->x;
    if (range_x <= 0) {
        range_x = 1;
    }
    st = &gw->map;
    wx = range_x;
    if (wx >= 5) {
        wx = 4;
    }
    range_x -= wx;
    if (range_x <= 0) {
        range_x = 1;
    }

    idy = dst_y << 16;
    idy >>= 16;
    delta = cy << 16;
    delta >>= 16;
    range_y = abs(idy - delta) - 4;
    if (range_y <= 0) {
        range_y = 1;
    }
    wy = range_y;
    if (wy >= 5) {
        wy = 4;
    }
    range_y -= wy;
    if (range_y <= 0) {
        range_y = 1;
    }

    if (rnd != 0) {
        s16 random_offset;

        random_offset = (u16)generate_random_value() % range_x;
        *out_x = random_offset;
        wx = cx + random_offset * dir_step_x[dir] + dir_step_x[dir] * wx;
        random_offset = (u16)generate_random_value() % range_y;
        *out_y = random_offset;
        wy = cy + random_offset * dir_step_y[dir] + dir_step_y[dir] * wy;
    } else {
        wx = cx + *out_x * dir_step_x[dir] + dir_step_x[dir] * wx;
        wy = cy + *out_y * dir_step_y[dir] + dir_step_y[dir] * wy;
    }

    for (;;) {
        s32 iy;
        s32 ix;
        s16 tile;
        DungeonGenerationCell *cell;
        s32 d;

        tile = walker->w.i & 0xFFE0;
        iy = cy;
        cell = &generation_cells[(iy << st->shiftX) + (ix = cx)];
        if (cell->height != CELL_HEIGHT_FILLED) {
            d = abs(cell->height - tile);
            if (d >= 33) {
                return -1;
            }
        }
        cell->height = tile;
        if (ix == wx && iy == wy) {
            break;
        }
        walker->v += *cost;
        count++;
        cx += dir_step_x[dir];
        cy += dir_step_y[dir];
    }

    if (wx != dst_x || wy != dst_y) {
        if (dir_step_x[dir_slot] != 0) {
            wy = dst_y;
        } else {
            wx = dst_x;
        }
        r = calculate_planar_heading(cx, cy, wx, wy);
        dir = (r >> DIRECTION_SHIFT) & 6;
        for (;;) {
            s32 iy;
            s32 ix;
            s16 tile;
            DungeonGenerationCell *cell;
            s32 d;

            tile = walker->w.i & 0xFFE0;
            iy = cy;
            cell = &generation_cells[(iy << st->shiftX) + (ix = cx)];
            if (cell->height != CELL_HEIGHT_FILLED) {
                d = abs(cell->height - tile);
                if (d >= 33) {
                    return -1;
                }
            }
            cell->height = tile;
            if (ix == wx && iy == wy) {
                break;
            }
            walker->v += *cost;
            count++;
            cx += dir_step_x[dir];
            cy += dir_step_y[dir];
        }
    }

    if (wx != dst_x || wy != dst_y) {
        r = calculate_planar_heading(cx, cy, dst_x, dst_y);
        dir = (r >> DIRECTION_SHIFT) & 6;
        for (;;) {
            s32 iy;
            s32 ix;
            s16 tile;
            DungeonGenerationCell *cell;
            s32 d;

            tile = walker->w.i & 0xFFE0;
            iy = cy;
            cell = &generation_cells[(iy << st->shiftX) + (ix = cx)];
            if (cell->height != CELL_HEIGHT_FILLED) {
                d = abs(cell->height - tile);
                if (d >= 33) {
                    return -1;
                }
            }
            cell->height = tile;
            if (ix == dst_x && iy == dst_y) {
                break;
            }
            walker->v += *cost;
            count++;
            cx += dir_step_x[dir];
            cy += dir_step_y[dir];
        }
    }
    return count;
}

/* Tries perpendicular directions when the next cell is flagged; otherwise keeps the direction. */
s16 choose_unblocked_cardinal_direction(s16 x, s16 y, s16 dir)
{
    s32 turn;
    s32 d;
    s16 nx;
    s16 ny;
    MapGrid *map = &g_game_work.map;

    nx = x + dir_step_x[dir];
    ny = y + dir_step_y[dir];
    if (generation_cells[(ny << map->shiftX) + nx].flags != 0) {
        for (turn = 2; turn < 7; turn += 4) {
            d = (dir + turn) & 6;
            nx = x + dir_step_x[d];
            ny = y + dir_step_y[d];
            if (generation_cells[(ny << map->shiftX) + nx].flags == 0) {
                return (dir + turn) & 6;
            }
        }
    }
    return dir;
}

/* Chooses a random point just outside the requested room edge, or (0, 0) for an inactive room. */
void pick_relative_room_edge_point(s16 side, s16 *out_x, s16 *out_y, DungeonRoom *room) {
    if (room->active == 0) {
        *out_x = 0;
        *out_y = 0;
        return;
    }

    switch (side) {
    case 0:
        *out_x = room->w;
        *out_y = ((u16)generate_random_value() % (room->h - 2)) + 1;
        break;

    case 2:
        *out_x = ((u16)generate_random_value() % (room->w - 2)) + 1;
        *out_y = room->h;
        break;

    case 4:
        *out_x = -1;
        *out_y = ((u16)generate_random_value() % (room->h - 2)) + 1;
        break;

    default:
        *out_x = ((u16)generate_random_value() % (room->w - 2)) + 1;
        *out_y = -1;
        break;
    }
}


s32 is_value_within_inclusive_bounds(s16 value, s32 lower_bound, s16 upper_bound)
{
    s32 in_range;
    s32 scaled_lower_bound;
    in_range = 0;
    scaled_lower_bound = lower_bound << 0x10;
    if ((value << 0x10) >= scaled_lower_bound) {
        in_range = upper_bound >= value;
    }
    return in_range;
}

/* Regenerates a room's terrain and features until its eligible tiles pass the traversal check. */
void generate_room_until_connected(DungeonRoom *region, s16 update_id) {
    do {
        fill_region_with_random_patches(region, update_id);
        /*
         * BUG: special rooms place items and traps before the path check. A retry redraws terrain without
         * clearing those records, leaving placements on the old layout.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        choose_random_region_feature(region, update_id);
    } while (check_room_connectivity(update_id) == 0);
    mask_generation_cell_rect(region->x, region->y, region->w, region->h, 0xF);
}

/* Changes tile kind, height, and flags at a randomly chosen coordinate parity within the room. */
void lower_blocked_tile_grid_in_room(DungeonRoom *rect, s32 rng_input_1)
{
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
                        tile->kind = (tile->flags >> 1) + CELL_KIND_HOLE;
                        tile->height -= HOLE_DEPTH;
                        tile->flags |= TILE_BLOCKED;
                    }
                    x++;
                } while (x < x_end);
            }
            y++;
        } while (y < y_end);
    }
}

/* Adds a room-sized special object in a free floor slot unless floor flags disable it. */
void place_monster_den_in_room(DungeonRoom *room, s32 unused)
{
    DungeonFloorObjectPosition *slot_data;
    s16 raw_size;
    s16 size;
    s32 room_area;
    s32 random_bonus;
    s32 x_offset;
    s32 slot_index;
    s32 y_offset;
    DungeonItemEntry *slot_info;
    if (!((dungeon_floor_flags) & FLOOR_NO_SPAWNS)) {
        random_bonus = generate_random_value() & 7;
        room_area = room->h * room->w;
        raw_size = (room_area >> 2) + random_bonus;
        size = raw_size;
        if (raw_size >= 0x1D) {
            size = 0x1C;
        }
        slot_index = 0;
        for (; slot_index < FLOOR_OBJECT_COUNT; slot_index++) {
            slot_info = &floor_objects[slot_index];
            slot_data = &dungeon_floor_object_positions[slot_index];
            if (slot_info->kind == ITEM_KIND_NONE) {
                x_offset = random_dungeon_range_16(0, (room->w - 1) & 0xFFFF);
                y_offset = random_dungeon_range_16(0, (room->h - 1) & 0xFFFF);
                slot_data->x = room->x + x_offset;
                slot_data->y = room->y + y_offset;
                slot_info->subtype = TRAP_ID_MONSTER_DEN;
                slot_info->kind = ITEM_KIND_TRAP;
                slot_info->flags = TRAP_HIDDEN | TRAP_STAYS_HIDDEN;
                slot_info->amount = size;
                slot_data->sprite_source = 0;
                return;
            }
        }
    }
}

/* Places randomly chosen traps on eligible room tiles and marks those tiles occupied. */
void place_room_trap_records(DungeonRoom *rect, s32 update_id)
{
    u16 tile_flags;
    s16 slot_limit_calc;
    s16 slot_limit;
    s16 item_kind;
    s16 stored_kind;
    s32 special_roll;
    s32 slot_index;
    u32 kind_roll;
    u16 item_flags;
    ItemCategory *item_category_table;
    s32 x_offset;
    s32 y_offset;

    special_roll = generate_random_value() & 0xFF;
    slot_limit_calc = ((rect->h * rect->w) >> 3) +
                 (generate_random_value() & 7);
    slot_limit = slot_limit_calc;
    if (slot_limit_calc >= 29) {
        slot_limit = 28;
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
                          rect->y + y_offset, 0, &tile_flags);
            if (!(tile_flags & (TILE_BLOCKED | TILE_HAS_ITEM | TILE_HAS_OBJECT))) {
                dungeon_floor_object_positions[slot_index].x = rect->x + x_offset;
                dungeon_floor_object_positions[slot_index].y = rect->y + y_offset;
                if (special_roll == 0) {
                    floor_objects[slot_index].subtype = TRAP_ID_BOMB;
                } else {
                    ShortItemRecord *trap_records;

                    kind_roll = generate_random_value() & 0xFFFF;
                    item_kind = (kind_roll % 19) + 1;
                    trap_records = item_category_table[ITEM_KIND_TRAP].records.brief;
                    item_flags = trap_records[item_kind].flags;
                    stored_kind = item_kind;
                    if ((item_flags & ITEM_RARITY_MASK) == ITEM_RARITY_MASK) {
                        continue;
                    }
                    floor_objects[slot_index].subtype = stored_kind;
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

/* Places random floor items in the room and marks eligible item tiles. */
void scatter_floor_items_in_room(DungeonRoom *region, s32 unused) {
    DungeonItemPosition *position;
    u16 tile_flags;
    s16 count;
    s32 i;
    s32 x;
    s32 y;

    count = ((region->h * region->w) >> 6) + (generate_random_value() & 7) + 4;
    if (count > 0x3C) {
        count = 0x3C;
    }
    for (i = count; i >= 0; i--) {
        position = &dungeon_ground_item_positions[i];
        x = random_dungeon_range_16(0, (region->w - 1) & 0xFFFF);
        y = random_dungeon_range_16(0, (region->h - 1) & 0xFFFF);
        position->x = region->x + x;
        position->y = region->y + y;
        if (get_offset_map_cell_value_and_flags(position->x - 1, position->y, 0, &tile_flags) == 0 || !(tile_flags & TILE_NO_ITEM_MASK)) {
            set_tile_flags_or_count_occupant(position->x, position->y, TILE_HAS_ITEM);
            /*
             * BUG: item rooms fill the low item slots before ordinary population and skip special
             * selection here. If every slot below the ordinary item limit is filled, population never calls the
             * special selector, suppressing the Blue Collar or Healing Herb instead of reserving a slot for it.
             * Found and documented by the Azure Dreams community (adrando.com/guide/bugs.html).
             */
            select_floor_item_with_special_overrides(&dungeon_ground_items[i].kind, &dungeon_ground_items[i].subtype, 0, 1);
        }
    }
}

/* Rolls for a special room feature or changes tile heights, allowing only one special feature. */
void choose_random_region_feature(DungeonRoom *region, s32 update_id) {
    u32 feature_roll;
    s16 saved_update_id = update_id;

    region->active = 1;
    feature_roll = generate_random_value() & 0xFF;
    switch (feature_roll) {
    case 0:
        region->active = 2;
        return;
    case 1:
        if (generation_special_feature_placed != 0) {
            break;
        }
        region->active = 3;
        generation_special_feature_placed = 1;
        place_monster_den_in_room(region, saved_update_id);
        return;
    case 2:
        if (generation_special_feature_placed != 0) {
            break;
        }
        generation_special_feature_placed = 1;
        region->active = 2;
        scatter_floor_items_in_room(region, saved_update_id);
        return;
    case 4:
        if (generation_special_feature_placed != 0) {
            break;
        }
        generation_special_feature_placed = 1;
        region->active = 4;
        place_room_trap_records(region, saved_update_id);
        return;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
        lower_blocked_tile_grid_in_room(region, saved_update_id);
    }
}

/* Fills room terrain, adds random raised or lowered patches, and writes its border. */
void fill_region_with_random_patches(DungeonRoom *rect, s32 update_id) {
    u32 value = rect->base_height;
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
    s16 fill_value;
    s32 style_value_hi;
    DungeonGenerationCell *cell;
    s32 patch_row;
    s32 right_hi;
    u32 col_hi;
    MapGrid *state = &scene_geometry;

    left = rect->x;
    top = rect->y;
    width = rect->w;
    height = rect->h;
    right = left + width;
    bottom = top + height;
    fill_value = value - 0x80;
    scan_y = top;

    if (top < bottom) {
        for (; scan_y < bottom; scan_y++) {
            scan_x = left;
            if ((left << 16) <
                (right_hi = right << 16)) {
                do {
                    col_hi = scan_x << 16;
                    scan_x++;
                    cell = &generation_cells[
                        (scan_y << state->shiftX) +
                        ((s32)col_hi >> 16)];
                    cell->kind = CELL_KIND_FLOOR + 6;
                    cell->height = fill_value;
                    cell->flags = 6;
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
            patch_width = ((signed_width - (patch_x - left)) / 2 +
                (generate_random_value() & 7)) - 4;
            patch_height = ((signed_height - (patch_y - top)) / 2 +
                (generate_random_value() & 7)) - 4;
            patch_style = (generate_random_value() & 7) != 0;

            rows_left = patch_height;
            if (patch_height > 0) {
                do {
                    s32 coord_hi = scan_y << 16;
                    s16 coord = coord_hi >> 16;
                    if (coord < bottom) {
                        cell_x = scan_x;
                        cols_left = patch_width;

                        if (cols_left > 0) {
                            s32 row_style;

                            patch_row = coord;
                            row_style = patch_style;
                            style_value_hi = (value - 0x40) << 16;
                            do {
                                s32 alt_value;
                                DungeonGenerationCell *patch_cell;
                                coord_hi = cell_x << 16;
                                coord = coord_hi >> 16;
                                if (coord < right) {
                                    cell = &generation_cells[(patch_row << state->shiftX) + coord];
                                    coord = swap_styles;
                                    if (coord != 0) {
                                        patch_cell = cell;
                                        if (row_style != 0) {
                                            raise_floor_cell_one_step(patch_cell, style_value_hi >> 16);
                                        } else {
                                            alt_value = value - 0xC0;
                                            lower_floor_cell_one_step(patch_cell, alt_value);
                                        }
                                    } else {
                                        patch_cell = cell;
                                        if (row_style != 0) {
                                            alt_value = value - 0xC0;
                                            lower_floor_cell_one_step(patch_cell, alt_value);
                                        } else {
                                            raise_floor_cell_one_step(patch_cell, style_value_hi >> 16);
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
    write_rectangular_border(left, top, right, bottom, value);
}

/* Writes corner and edge tile kinds, heights, and flags around a rectangle. */
void write_rectangular_border(s16 left_x, s16 top_y, s16 right_x, s16 bottom_y, s16 tile_value_base) {
    DungeonGenerationCell *tile;
    DungeonGenerationCell *opposite_tile;
    MapGrid *info;
    s16 tile_value;
    s16 x;
    s16 y;
    info = &g_game_work.map;
    tile = &generation_border_cell_base_alias[((top_y - 1) << info->shiftX) + left_x];
    tile->kind = CELL_KIND_ROOM_TOP_LEFT;
    tile_value = tile_value_base + 0x40;
    tile->height = tile_value;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[((top_y - 1) << info->shiftX) + right_x] + 1;
    tile->kind = CELL_KIND_ROOM_TOP_RIGHT;
    tile->height = tile_value;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[(bottom_y << info->shiftX) + left_x];
    tile->kind = CELL_KIND_ROOM_BOTTOM_LEFT;
    tile->height = tile_value;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[(bottom_y << info->shiftX) + right_x] + 1;
    tile->kind = CELL_KIND_ROOM_BOTTOM_RIGHT;
    tile->height = tile_value;
    tile->flags = FLOOR_STEP_TOP;

    tile = &generation_border_cell_base_alias[((top_y - 1) << info->shiftX) + left_x] + 1;
    opposite_tile = &generation_border_cell_base_alias[(bottom_y << info->shiftX) + left_x] + 1;
    x = left_x;
    if (left_x < right_x) {
        do {
            x++;
            tile->kind = CELL_KIND_ROOM_EDGE_TOP;
            opposite_tile->kind = CELL_KIND_ROOM_EDGE_BOTTOM;
            opposite_tile->height = tile_value;
            tile->height = tile_value;
            opposite_tile->flags = FLOOR_STEP_TOP;
            tile->flags = FLOOR_STEP_TOP;
            tile++;
            opposite_tile++;
        } while (x < right_x);
    }

    y = top_y;
    tile = &generation_border_cell_base_alias[(y << info->shiftX) + left_x];
    opposite_tile = &generation_border_cell_base_alias[(y << info->shiftX) + right_x] + 1;
    if (y < bottom_y) {
        do {
            y++;
            tile->kind = CELL_KIND_ROOM_EDGE_LEFT;
            opposite_tile->kind = CELL_KIND_ROOM_EDGE_RIGHT;
            opposite_tile->height = tile_value;
            tile->height = tile_value;
            opposite_tile->flags = FLOOR_STEP_TOP;
            tile->flags = FLOOR_STEP_TOP;
            tile += 1 << info->shiftX;
            opposite_tile += 1 << info->shiftX;
        } while (y < bottom_y);
    }
}

/* Deactivates the room and clears its generation cells, including the surrounding margin. */
void clear_region_grid_rectangle(DungeonRoom *region)
{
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
    region->active = 0;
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
                    cell->kind = 0;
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
 * While the step count is below nine, increments both counters and advances the paired offset by
 * 0x20.
 */
void raise_floor_cell_one_step(DungeonGenerationCell *step_state, s32 update_id)
{
    if (step_state->flags < FLOOR_STEP_TOP) {
        step_state->kind++;
        step_state->height += FLOOR_STEP_HEIGHT;
        step_state->flags++;
    }
}

/*
 * While the signed step count is positive, decrements both counters and retreats the paired offset
 * by 0x20.
 */
void lower_floor_cell_one_step(DungeonGenerationCell *step_state, s16 update_id)
{
    if ((s16)step_state->flags > 0) {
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

/* Adjusts supported terrain tile variants within each active room. */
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
    if (area->active != 0) {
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
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT + FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT, CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT + FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + 2 * FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT, CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT + FLOOR_STEP_TOP) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, CELL_KIND_FLOOR_EXIT + 3 * FLOOR_STEP_COUNT, amount_small);
                } else if (is_value_within_inclusive_bounds(*tile_id, 0x6B, 0x6F) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, 0x6B, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, 0x70, 0x74) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, 0x70, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, 0x75, 0x79) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, 0x75, amount_large);
                } else if (is_value_within_inclusive_bounds(*tile_id, 0x7A, 0x7E) != 0) {
                    empty_floor_tile_hook(x, y, tile_id, 0x7A, amount_large);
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
    if (area_index >= 0x24) {
        return;
    }
    goto outer_loop;
}

/* Does nothing: called for each floor tile of a decorated kind with the first number of its kind range and an amount. */
void empty_floor_tile_hook(s32 x, s32 y, u16 *tile, s32 kind, s32 amount) { }
