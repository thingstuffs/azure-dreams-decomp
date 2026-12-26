/* Flagged tile scan. */
#include "town/map/flagged_tile_scan_g00593.h"
#include "slus/tile_key_pair_count_data.h"
#include "town/map.h"

/* Appends an accepted byte pair to the first list and marks its end. */
void append_valid_key_pair(s32 first_value, s32 second_value, u32 unused_cell) {
    TileCoordinateRecord *entry;

    if (tile_key_pair_count < 64) {
        if (has_tile_coordinate_pair(first_value, second_value) == 0) {
            entry = &tile_coordinate_records[tile_key_pair_count];
            entry->tile_x = first_value;
            entry->tile_y = second_value;
            tile_key_pair_count++;
            entry[1].tile_x = 0;
        }
    }
}

/* Visit and count flagged grid cells along two opposite directions for up to ten steps. */
s16 count_flagged_cells_in_opposite_directions(s32 dir, s16 start_x, s16 start_y) {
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
    u32 flags;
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
    reverse_dir = (dir - 2) & DIRECTION_MASK;
    forward_dir = (dir + 2) & DIRECTION_MASK;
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
            flags = *cell;
            if (flags & TOWN_CELL_CAN_FADE) {
                *cell = flags | TOWN_CELL_SEE_THROUGH;
                append_valid_key_pair((u16)fwd_x, (u16)fwd_y, flags);
                fwd_count++;
                /* BYTES: The Y steps follow the X steps; the element (dir_step_x + 8)[forward_dir] scales the index again in the loop. */
                fwd_y += *(u16 *)(forward_offset + (u8 *)(dir_step_x + 8));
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
            flags = *cell;
            if (flags & TOWN_CELL_CAN_FADE) {
                *cell = flags | TOWN_CELL_SEE_THROUGH;
                append_valid_key_pair((u16)rev_x, (u16)rev_y, flags);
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

/* Counts flagged tiles along a direction for up to ten in-bounds positions. */
s32 count_flagged_tiles_along_direction(s16 direction, s16 start_x, s16 start_y) {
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
            if (count_flagged_cells_in_opposite_directions(direction, x, y) >= 2) {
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
void clear_flagged_cells_and_reset_list(void) {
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

/* Clears visited tile flags, then scans from the camera's tile in a direction selected by the view angle. */
void scan_flagged_tiles_from_camera(void) {
    GameView *state = &g_game_work.view;
    u32 firstScaledAngle;
    u32 secondScaledAngle;
    u32 controlAngle;

    clear_flagged_cells_and_reset_list();
    firstScaledAngle = (u16)state->camera_position.vx >> 6;
    secondScaledAngle = (u16)state->camera_position.vy >> 6;
    controlAngle = (u16)state->camera_rotation.parts.viewAngle;
    if (controlAngle & 0x3FF) {
        count_flagged_tiles_along_direction(
            (((ANGLE_QUARTER_TURN - controlAngle) & ANGLE_MASK) - ANGLE_QUARTER_TURN <= ANGLE_HALF_TURN) * 4,
            firstScaledAngle,
            secondScaledAngle);
    }
}
