#include "town/map/camera_tile_transparency.h"
#include "slus/tile_key_pair_count_data.h"
#include "town/map.h"
#include "dungeon/level/movement_limits.h"

enum { FADE_SCAN_QUARTER_MASK = 0x3FF };

/* Adds a map cell to the list of see-through cells unless it is listed or 64 are held, and ends the list. */
void append_valid_key_pair(s32 tile_x, s32 tile_y, u32 unused_cell) {
    TileCoordinateRecord *entry;

    if (tile_key_pair_count < 64) {
        if (has_tile_coordinate_pair(tile_x, tile_y) == 0) {
            entry = &tile_coordinate_records[tile_key_pair_count];
            entry->tile_x = tile_x;
            entry->tile_y = tile_y;
            tile_key_pair_count++;
            entry[1].tile_x = 0;
        }
    }
}

/* Marks see-through the run of fadeable cells to both sides of a cell, across dir, up to ten each way. Returns the sum
 * of the two runs, which counts the start cell twice. */
s16 mark_see_through_cells_both_ways(s32 dir, s16 start_x, s16 start_y) {
    MapGrid *grid = &scene_geometry;
    u16 *cells;
    u16 reverse_dir;
    u16 fwd_count;
    u16 rev_count;
    s32 forward_offset;
    s16 *forward_x;
    s32 forward_dir;
    s32 reverse;
    s16 *step_x;
    s16 fwd_x;
    s16 fwd_y;
    s16 rev_x;
    s16 rev_y;
    s16 fwd_blocked;
    s16 rev_blocked;
    u16 *cell;
    u32 tile_entry;
    s32 step;
    s32 one;

    rev_blocked = 0;
    fwd_blocked = 0;
    rev_x = start_x;
    fwd_x = start_x;
    rev_y = start_y;
    fwd_y = start_y;
    step = 0;
    one = 1;
    cells = scene_geometry.cells;
    step_x = dir_step_x;
    rev_count = 0;
    fwd_count = 0;
    reverse_dir = (dir - DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
    forward_dir = (dir + DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
    forward_offset = forward_dir * 2;
    forward_x = &step_x[forward_dir];
    reverse = dir;
    do {
        if (fwd_x < 0 || fwd_x >= (one << grid->shiftX)) {
            fwd_blocked = 1;
        }
        if (fwd_y < 0 || fwd_y >= (one << grid->shiftY)) {
            fwd_blocked = 1;
        }
        if (fwd_blocked == 0) {
            cell = &cells[fwd_x + (fwd_y << grid->shiftX)];
            tile_entry = *cell;
            if (tile_entry & TOWN_CELL_CAN_FADE) {
                *cell = tile_entry | TOWN_CELL_SEE_THROUGH;
                append_valid_key_pair((u16)fwd_x, (u16)fwd_y, tile_entry);
                fwd_count++;
                /* BYTES: The Y steps follow the X steps; the element (dir_step_x + 8)[forward_dir] scales the index again in the loop. */
                fwd_y += *(u16 *)(forward_offset + (u8 *)(dir_step_x + DIRECTION_COUNT));
                fwd_x += *forward_x;
            } else {
                fwd_blocked = 1;
            }
        }
        if (rev_x < 0 || rev_x >= (one << grid->shiftX)) {
            rev_blocked = 1;
        }
        if (rev_y < 0 || rev_y >= (one << grid->shiftY)) {
            rev_blocked = 1;
        }
        if (rev_blocked == 0) {
            cell = &cells[rev_x + (rev_y << grid->shiftX)];
            tile_entry = *cell;
            if (tile_entry & TOWN_CELL_CAN_FADE) {
                *cell = tile_entry | TOWN_CELL_SEE_THROUGH;
                append_valid_key_pair((u16)rev_x, (u16)rev_y, tile_entry);
                rev_count++;
                reverse = reverse_dir;
                rev_x += step_x[reverse];
                rev_y += dir_step_y[reverse];
            } else {
                rev_blocked = 1;
            }
        }
        step++;
    } while (step < 10);
    return (fwd_count + rev_count);
}

/* Looks at up to ten cells along direction for the first fadeable one and marks the run across it. Returns 1 if there
 * was one, else 0. */
s32 mark_see_through_rows_along_direction(s16 direction, s16 start_x, s16 start_y) {
    s16 x = start_x;
    s16 y = start_y;
    s32 steps_left = 10;
    s16 flagged_count = 0;
    MapGrid *map = &g_game_work.map;
    u16 *cells = map->cells;
    u16 *cell;

    if (start_x < 0 || start_x >= (1 << map->shiftX) || start_y < 0 || start_y >= (1 << map->shiftY)) {
        return 0;
    }
    do {
        cell = &cells[x + (y << map->shiftX)];
        if (*cell & TOWN_CELL_CAN_FADE) {
            flagged_count++;
            if (mark_see_through_cells_both_ways(direction, x, y) >= 2) {
                break;
            }
        }
        x += dir_step_x[direction];
        if (x < 0 || x >= (1 << map->shiftX)) {
            break;
        }
        y += dir_step_y[direction];
        if (y < 0 || y >= (1 << map->shiftY)) {
            break;
        }
        steps_left--;
    } while (steps_left > 0);
    return flagged_count;
}

/* Clears TOWN_CELL_SEE_THROUGH on every listed map cell and empties the coordinate list. */
void clear_see_through_cells_and_list(void) {
    TileCoordinateRecord *coordinateEntry;
    u16 *cell;
    MapGrid *gridDescriptor;
    u16 *gridBase;

    gridDescriptor = &g_game_work.map;
    coordinateEntry = tile_coordinate_records;
    gridBase = gridDescriptor->cells;
    for (; coordinateEntry->tile_x != 0; coordinateEntry++) {
        cell = &gridBase[coordinateEntry->tile_x + (coordinateEntry->tile_y << gridDescriptor->shiftX)];
        *cell &= 0xFFFF & ~TOWN_CELL_SEE_THROUGH;
    }
    tile_key_pair_count = 0;
    tile_coordinate_records->tile_x = 0;
}

/* The fade scan rotates indices into the eight direction steps. */
enum FadeScanTurn {
    FADE_SCAN_HALF_STEPS = 4, /* Reverse the scan direction for the opposite camera angles */
};

/* Clears the see-through marks, then, unless the view angle is a multiple of a quarter turn, marks anew from the tile
 * of the camera position in direction 0 or 4, by the angle. */
void refresh_see_through_tiles_from_camera(void) {
    GameView *view = &g_game_work.view;
    u32 tile_x;
    u32 tile_y;
    u32 controlAngle;

    clear_see_through_cells_and_list();
    tile_x = (u16)view->camera_position.vx >> TILE_SHIFT;
    tile_y = (u16)view->camera_position.vy >> TILE_SHIFT;
    controlAngle = (u16)view->camera_rotation.parts.viewAngle;
    if (controlAngle & FADE_SCAN_QUARTER_MASK) {
        mark_see_through_rows_along_direction(
            (((ANGLE_QUARTER_TURN - controlAngle) & ANGLE_MASK) - ANGLE_QUARTER_TURN <= ANGLE_HALF_TURN) *
                FADE_SCAN_HALF_STEPS,
            tile_x,
            tile_y);
    }
}
