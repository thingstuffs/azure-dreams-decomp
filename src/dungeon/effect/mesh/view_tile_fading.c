/* Marks tiles beside or along a direction and clears flags on listed tiles. */
#include "dungeon/effect/mesh.h"

#include "common.h"
#include "dungeon/effect/mesh/generation_tile_flags.h"
#include "shared/game_work.h"
#include "shared/dir_step.h"

#include "slus/owned_800448BC.h"
#include "dungeon/level.h"

/* Marks and processes up to ten eligible tiles in each perpendicular direction, returning the total. */
s16 mark_tiles_beside_direction(s16 direction, s16 origin_x, s16 origin_y) {
    MapGrid *map = &g_game_work.map;
    s16 second_stopped = 0;
    s16 first_stopped = 0;
    s16 plus_dir = (direction + DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
    s16 minus_dir = (direction - DIRECTION_QUARTER_TURN) & DIRECTION_MASK;
    u16 first_count;
    u16 second_count;
    s16 first_x = dir_step_x[direction] + origin_x;
    s16 first_y = dir_step_y[direction] + origin_y;
    s16 second_x = dir_step_x[minus_dir] + first_x;
    s16 second_y = dir_step_y[minus_dir] + first_y;
    s32 step = 0;

    first_count = second_count = 0;

    do {
        if (first_x < 0 || first_x >= (1 << map->shiftX)) {
            first_stopped = 1;
        }
        if (first_y < 0 || first_y >= (1 << map->shiftY)) {
            first_stopped = 1;
        }
        if (!first_stopped) {
            DungeonGenerationCell *tile = &generation_cells[first_x + (first_y << map->shiftX)];
            if (tile->flags & TILE_CAN_FADE) {
                first_count++;
                tile->flags |= TILE_SEE_THROUGH;
                append_dungeon_see_through_tile((u16)first_x, (u16)first_y,
                                                round_sampled_height_to_cell_boundary(first_x, first_y),
                                                tile->flags & TILE_FADE_WITH_HEIGHT);
                first_x += dir_step_x[plus_dir];
                first_y += dir_step_y[plus_dir];
            } else {
                first_stopped = 1;
            }
        }

        if (second_x < 0 || second_x >= (1 << map->shiftX)) {
            second_stopped = 1;
        }
        if (second_y < 0 || second_y >= (1 << map->shiftY)) {
            second_stopped = 1;
        }
        if (!second_stopped) {
            DungeonGenerationCell *tile = &generation_cells[second_x + (second_y << map->shiftX)];
            if (tile->flags & TILE_CAN_FADE) {
                second_count++;
                tile->flags |= TILE_SEE_THROUGH;
                append_dungeon_see_through_tile((u16)second_x, (u16)second_y,
                                                round_sampled_height_to_cell_boundary(second_x, second_y),
                                                tile->flags & TILE_FADE_WITH_HEIGHT);
                second_x += dir_step_x[minus_dir];
                second_y += dir_step_y[minus_dir];
            } else {
                second_stopped = 1;
            }
        }
    } while (++step < 10);

    return first_count + second_count;
}

/* Walks up to eleven steps and makes see-through the rows of fadeable tiles crossing the path, until a row has two.
 * Returns the hits. */
s32 mark_fading_tiles_along_direction(s16 scan_direction, s32 start_x, s32 start_y) {
    MapGrid *map = &g_game_work.map;
    s32 direction = scan_direction;
    s32 remaining = 11;
    s32 count = 0;
    s16 x;
    s16 y;
    u16 flags;

    x = start_x - dir_step_x[direction];
    if (x < 0 || x >= (1 << map->shiftX)) {
        return 0;
    }
    y = start_y - dir_step_y[direction];
    if (y < 0 || y >= (1 << map->shiftY)) {
        return 0;
    }
    do {
        if (get_offset_map_cell_value_and_flags(x, y, direction, &flags) != CELL_KIND_EMPTY &&
            (flags & TILE_CAN_FADE)) {
            count++;
            if (mark_tiles_beside_direction(direction, x, y) >= 2) {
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
    } while (--remaining > 0);

    return (s16)count;
}

/* Clear TILE_SEE_THROUGH on the listed tiles and reset the list. */
void clear_listed_tile_flags(void) {
    TileCoordinateRecord *entry;
    DungeonGenerationCell *tile;
    MapGrid *map_config;

    map_config = &g_game_work.map;
    for (entry = tile_coordinate_records; entry->tile_x != 0; entry++) {
        tile = &generation_cells[entry->tile_x + (entry->tile_y << map_config->shiftX)];
        tile->flags &= 0xFFFF & ~TILE_SEE_THROUGH;
    }
    tile_key_pair_count = 0;
    tile_coordinate_records->tile_x = 0;
}

/* Clears the see-through tile marks and marks tiles anew, scanning from the camera along directions set by the view
 * angle. */
void mark_tiles_in_view_direction(void) {
    GameWork *game_work;
    GameView *direction_work;
    s32 next_axis_direction;
    s32 axis_index = 0;
    s16 *y_step;
    s16 coord_x;
    s16 coord_y;
    s32 facing;
    s32 direction;
    s32 diagonal_x;
    s32 next_direction;
    s32 offset_x_high;
    s32 last_direction;
    s32 last_y_high;
    s16 *x_step;
    s16 *diagonal_x_step;

    game_work = &g_game_work;
    direction_work = &game_work->view;
    if (sync_saved_view_vectors() != 0) {
        facing = DIRECTION_QUARTER_TURN - ((game_work->view.camera_rotation.parts.viewAngle + ANGLE_STEP / 2) >>
                                           DIRECTION_SHIFT);
        clear_listed_tile_flags();
        coord_x = (u16)direction_work->camera_position.vx >> TILE_SHIFT;
        coord_y = (u16)direction_work->camera_position.vy >> TILE_SHIFT;
        direction = facing & DIRECTION_MASK;
        if (facing & DIRECTION_DIAGONAL_BIT) {
            diagonal_x = coord_x;
            mark_fading_tiles_along_direction((direction + 1) & DIRECTION_MASK, diagonal_x, coord_y);
            mark_fading_tiles_along_direction((direction - 1) & DIRECTION_MASK, diagonal_x, coord_y);
            next_direction = direction + 3;
            next_direction &= DIRECTION_MASK;
            diagonal_x_step = dir_step_x;
            diagonal_x_step = &diagonal_x_step[direction];
            mark_fading_tiles_along_direction(next_direction, (s16)(diagonal_x + (*diagonal_x_step * 10)),
                                              (s16)(coord_y + (dir_step_y[direction] * 10)));
            mark_fading_tiles_along_direction((direction - 3) & DIRECTION_MASK,
                                              (s16)(diagonal_x + (*diagonal_x_step * 10)),
                                              (s16)(coord_y + (dir_step_y[direction] * 10)));
        } else {
            axis_index = direction;
            mark_fading_tiles_along_direction(axis_index, coord_x, coord_y);
            next_axis_direction = axis_index + DIRECTION_QUARTER_TURN;
            next_axis_direction &= DIRECTION_MASK;
            mark_fading_tiles_along_direction(next_axis_direction, coord_x, coord_y);
            last_direction = axis_index - DIRECTION_QUARTER_TURN;
            last_direction &= DIRECTION_MASK;
            mark_fading_tiles_along_direction(last_direction, coord_x, coord_y);
            next_direction = axis_index + DIRECTION_HALF_TURN;
            next_direction &= DIRECTION_MASK;
            x_step = dir_step_x;
            x_step = &x_step[axis_index];
            offset_x_high = (coord_x + (*x_step * 10)) << 16;
            y_step = &dir_step_y[axis_index];
            mark_fading_tiles_along_direction(next_direction, offset_x_high >> 16, (s16)(coord_y + (*y_step * 10)));
            mark_fading_tiles_along_direction(next_axis_direction, (s16)(coord_x + (*x_step * 10)),
                                              (s16)(coord_y + (*y_step * 10)));
            last_y_high = (coord_y + (*y_step * 10)) << 16;
            mark_fading_tiles_along_direction(last_direction, (s16)(coord_x + *x_step * 10),
                                              last_y_high >> 16);
        }
    }
}
