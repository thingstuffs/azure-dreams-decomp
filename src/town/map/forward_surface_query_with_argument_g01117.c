/* Forward surface query with argument. */
#include "town/map/forward_surface_query_with_argument_g01117.h"
#include "sdk/libc.h"

/* Pass the signed position components and plane output to the height query. */
s16 find_min_qualifying_plane_height_at(const IntVector3 *record, TownMapVector **plane_out) {
    return find_min_qualifying_plane_height(record->x >> 16, record->y >> 16, record->z >> 16, plane_out);
}

/* Pass three signed record components to find_highest_surface_within_range. */
s32 find_highest_surface_within_range_at(const FixedVector3 *record) {
    return find_highest_surface_within_range(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Pass three signed record components to find_smallest_surface_x_across_tiles. */
s32 find_smallest_surface_x_at(const FixedVector3 *record) {
    return find_smallest_surface_x_across_tiles(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_greatest_cell_intersection_at(const FixedVector3 *components) {
    return find_greatest_cell_intersection(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_lowest_surface_height_at(const FixedVector3 *components) {
    return find_lowest_surface_height(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_highest_valid_cell_height_at(const FixedVector3 *components) {
    return find_highest_valid_cell_height(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Set the two view scales from the stored shift counts. */
void update_map_world_extents(void)
{
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;

    town_map_column_extent = 0x40 << map->shiftX;
    town_map_row_extent = 0x40 << map->shiftY;
}

/* Finds the lowest qualifying surface height and plane at the query position. */
s32 find_min_qualifying_plane_height(u32 query_x, u32 query_y, s16 query_height, TownMapVector **plane_out)
{
    ScratchQuad *scratch;
    GameWork *globals;
    MapGrid *world;
    u16 *tiles;
    Vec8 *vertices;
    TownMapVector *planes;
    TownIndexedSurfaceCell *face;
    s16 x;
    s16 y;
    TownMapVector **result_plane;
    s32 threshold;
    s32 left_half;
    s32 cell_x_coord;
    s32 cell_y_coord;
    s16 cell;
    u16 local_x;
    u16 local_y;
    s32 height;
    s32 x_step;
    s32 x_sum;
    s16 signed_x;
    u32 scan_x_value;
    u32 query_x_value;
    u32 masked_y;
    u8 skip;
    u32 masked_x;

    query_x_value = query_x + query_y;
    query_x_value -= query_y;
    x = query_x_value;
    y = query_y;
    result_plane = plane_out;
    scratch = (ScratchQuad *)0x1F800000;
    scratch->plane_best = 0x400;
    scratch->result = &town_default_surface_plane;
    masked_y = query_y & 0x3F;
    globals = &g_game_work;
    world = &globals->map;
    masked_x = query_x & 0x3F;
    threshold = query_height - 0x14;
    scratch->x = masked_x;
    scratch->y = masked_y;
    scratch->plane_threshold = threshold;
    planes = world->surface_planes;
    scratch->base_x = masked_x;
    left_half = (s32)masked_x < 0x20;
    scratch->base_y = masked_y;
    scratch->planes = planes;
    tiles = world->cells;
    vertices = world->vertices;

    if (!left_half) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }
    if (scratch->y < 0x20) {
        scratch->scan.y_step = -0x40;
    } else {
        scratch->scan.y_step = 0x40;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = x;
    scratch->scan.start_row = y;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < 2) {
        y = scratch->scan.start_row + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (y >= town_map_row_extent) {
                break;
            }
        } else if (y < 0) {
            break;
        }
        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;

        while (scratch->scan.inner_count < 2) {
            x_sum = scratch->scan.start_column + (u16)scratch->scan.inner_offset;
            if ((u16)x_sum != 0) {
                x_step = scratch->scan.x_step;
            } else {
                x_step = scratch->scan.x_step + ((u16)x_sum != 0);
            }
            scan_x_value = x_sum + x_step;
            scan_x_value -= x_step;
            x = scan_x_value;
            if (x_step >= 0) {
                if ((s16)x_sum >= town_map_column_extent) {
                    break;
                }
            } else {
                signed_x = x_sum;
                if (signed_x < 0) {
                    break;
                }
            }
            cell_x_coord = x;
            cell = world->maskX & (cell_x_coord / 64);
            scratch->cell_index = cell;
            cell_y_coord = y;
            cell += (s16)(world->maskY & (cell_y_coord / 64)) << world->shiftX;
            scratch->cell_index = cell;
            if (tiles[cell] != 0) {
                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                face = world->cell_faces[(tiles[scratch->cell_index] & TOWN_CELL_MODEL_MASK)];
                while (scratch->planes[face->plane].z < 0) {
                    if (!(face->edge_flags & 1)) {
                        local_x = scratch->x;
                        local_y = scratch->y;

                        memcpy(&scratch->corners[0], &vertices[face->v0].xy, sizeof(vertices[face->v0].xy));
                        scratch->corners[0].vx -= local_x;
                        scratch->corners[0].vy -= local_y;

                        memcpy(&scratch->corners[1], &vertices[face->v2].xy, sizeof(vertices[face->v2].xy));
                        scratch->corners[1].vx -= local_x;
                        scratch->corners[1].vy -= local_y;

                        memcpy(&scratch->corners[2], &vertices[face->v6].xy, sizeof(vertices[face->v6].xy));
                        scratch->corners[2].vx -= local_x;
                        scratch->corners[2].vy -= local_y;

                        memcpy(&scratch->corners[3], &vertices[face->v4].xy, sizeof(vertices[face->v4].xy));
                        scratch->corners[3].vx -= local_x;
                        scratch->corners[3].vy -= local_y;
                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            height = (scratch->planes[face->plane].x *
                                      ((s16)vertices[face->v0].xy -
                                       scratch->x) +
                                      scratch->planes[face->plane].y *
                                      ((s16)(vertices[face->v0].xy >> 16) -
                                       scratch->y) +
                                      scratch->planes[face->plane].z *
                                      vertices[face->v0].z) /
                                     scratch->planes[face->plane].z;
                            scratch->plane_height = height;
                            if (height >= scratch->plane_threshold && height < scratch->plane_best) {
                                scratch->plane_best = height;
                                scratch->result = &scratch->planes[face->plane];
                            }
                        }
                    }

                    skip = face->skip;
                    if ((skip & 0xF) == 1) {
                        if ((s8)face->edge_flags < 0) {
                            break;
                        }
                        if (skip & 0xF0) {
                            face += (skip >> 4) + 1;
                            continue;
                        }
                    }
                    face++;
                }
            }
            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }

        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }

    *result_plane = scratch->result;
    return (s16)scratch->plane_best;
}

/* Find the highest surface at the given position within 20 units above the height. */
s16 find_highest_surface_within_range(s32 world_x, s32 world_y, s16 height) {
    u32 x_sum;
    s16 scan_x = world_x;
    s16 scan_y = world_y;
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    GameWork *global = &g_game_work;
    MapGrid *map;
    u16 *grid;
    Vec8 *vertices;
    TownMapVector *plane_base;
    u32 plane_index;
    u32 normal_index;
    u32 vertex_index;
    s32 biased_x;
    s32 biased_y;
    s32 tile_x;
    s32 tile_index;
    s16 row_y;
    s16 col_x;
    s16 normal_z;
    s16 local_x;
    s32 result;
    s32 offset_x = world_x & 0x3F;
    s32 offset_y = world_y & 0x3F;

    scratch->plane_best = -0x7FFF;
    map = &global->map;
    scratch->x = offset_x;
    scratch->y = offset_y;
    scratch->plane_threshold = height + 0x14;
    scratch->base_y = offset_y;
    scratch->planes = map->surface_planes;
    scratch->base_x = offset_x;
    grid = global->map.cells;
    vertices = map->vertices;
    if (scratch->x >= 0x20) {
        offset_x = 0;
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }
    if (scratch->y < 0x20) {
        scratch->scan.y_step = -0x40;
    } else {
        scratch->scan.y_step = 0x40;
    }
    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_y;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < 2) {
        scan_y = scratch->scan.start_row + scratch->scan.outer_offset;
        row_y = scan_y;
        if (scratch->scan.y_step >= 0) {
            if (row_y >= town_map_row_extent)
                return scratch->plane_best;
        } else {
            if (row_y < 0)
                return scratch->plane_best;
        }
        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < 2) {
            s32 x_step;
            x_sum = scratch->scan.start_column + (u16)scratch->scan.inner_offset;
            x_step = scratch->scan.x_step;
            scan_x = x_sum;
            col_x = x_sum;
            if (x_step >= 0) {
                if (col_x >= town_map_column_extent)
                    break;
            } else {
                col_x = x_sum;
                if (col_x < 0)
                    break;
            }
            biased_x = scan_x;
            if (biased_x < 0)
                biased_x += 0x3F;
            tile_x = (u16)map->maskX & (biased_x >> 6);
            scratch->cell_index = tile_x;
            biased_y = scan_y;
            tile_index = tile_x + ((s16)(map->maskY & (biased_y / 64)) << map->shiftX);
            scratch->cell_index = tile_index;

            if (grid[scratch->cell_index] != 0) {
                TownHeightFace *cell;
                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                cell = map->cell_faces[grid[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                /* The indexed face is as long as two of these records; its flags end the second. */
                if (!(cell[1].edge_flags & 0x40)) {
                    cell--;
                    do {
                        if ((scratch->planes[cell->plane].z > 0) && !(cell->edge_flags & 1)) {
                            memcpy(&scratch->corners[0], &vertices[cell->v4].xy, sizeof(vertices[cell->v4].xy));
                            scratch->corners[0].vx -= scratch->x;
                            scratch->corners[0].vy -= scratch->y;
                            memcpy(&scratch->corners[1], &vertices[cell->v6].xy, sizeof(vertices[cell->v6].xy));
                            scratch->corners[1].vx -= scratch->x;
                            scratch->corners[1].vy -= scratch->y;
                            memcpy(&scratch->corners[2], &vertices[cell->v2].xy, sizeof(vertices[cell->v2].xy));
                            scratch->corners[2].vx -= scratch->x;
                            scratch->corners[2].vy -= scratch->y;
                            memcpy(&scratch->corners[3], &vertices[cell->v0].xy, sizeof(vertices[cell->v0].xy));
                            scratch->corners[3].vx -= scratch->x;
                            scratch->corners[3].vy -= scratch->y;
                            result = check_scratch_quad_half_turn_gaps(scratch);
                            if (result != 0) {
                                s32 term_x;
                                s32 term_y;
                                s32 term_z;
                                if ((result & 1) != 0)
                                    plane_index = cell->plane;
                                else
                                    plane_index = cell->plane + ((result & 1) != 0);
                                plane_base = scratch->planes;
                                vertex_index = cell->v0;
                                local_x = scratch->x;
                                if (plane_base != 0)
                                    normal_index = plane_index;
                                else
                                    normal_index = plane_index + (plane_base != 0);
                                normal_z = plane_base[normal_index].z;
                                term_x = plane_base[normal_index].x *
                                         ((s16)vertices[vertex_index].xy - local_x);
                                term_y = plane_base[normal_index].y *
                                         ((s16)(vertices[vertex_index].xy >> 16) -
                                          scratch->y);
                                term_z = normal_z * vertices[vertex_index].z;
                                result = term_x + term_y + term_z;
                                scratch->plane_height = result / normal_z;
                                if (scratch->plane_threshold >= scratch->plane_height &&
                                    scratch->plane_best < scratch->plane_height)
                                    scratch->plane_best = scratch->plane_height;
                            }
                        }
                        if ((s8)cell->edge_flags < 0)
                            break;
                        cell--;
                    } while (1);
                }
            }
            scratch->scan.inner_count += 1;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }
        scratch->scan.outer_count += 1;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }
    return scratch->plane_best;
}

/* Finds the smallest eligible surface X coordinate across neighboring grid tiles. */
s16 find_smallest_surface_x_across_tiles(s32 query_x, s32 query_y, s32 query_z)
{
    ScratchQuad *scratch;
    MapGrid *grid;
    u16 *occupancy;
    GameWork *grid_data;
    TownMapVector *vertices;
    TownIndexedSurfaceCell *entry;
    s16 block_base;
    s16 tile;
    s16 candidate_x;
    s16 x;
    s16 y;
    s16 row_y;
    s32 plane_x;
    s16 column_x;

    x = query_x;
    y = query_y;
    scratch = (ScratchQuad *)0x1F800000;
    scratch->x_range.best = 0x7FFF;
    block_base = query_x & ~0x3F;
    scratch->x_range.base = block_base;
    scratch->x_range.bound = (s16)query_x - block_base - 0x14;
    scratch->y = query_y & 0x3F;
    scratch->z = query_z;
    grid_data = &g_game_work;
    grid = &grid_data->map;
    scratch->x = query_x & 0x3F;
    query_x &= 0x3F;
    scratch->base_y = query_y & 0x3F;
    scratch->planes = grid->surface_planes;
    occupancy = grid_data->map.cells;
    vertices = grid->vertices;
    if (query_x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }
    if (scratch->y >= 0x20) {
        s32 y_step_pos = 0x40;
        scratch->scan.y_step = y_step_pos;
    } else {
        s32 y_step_neg = -0x40;
        scratch->scan.y_step = y_step_neg;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = x;
    scratch->scan.start_row = y;
    scratch->scan.outer_offset = 0;
    while (scratch->scan.outer_count < 2) {
        row_y = scratch->scan.start_row + (u16)scratch->scan.outer_offset;
        y = row_y;
        if (scratch->scan.y_step >= 0) {
            if (row_y >= town_map_row_extent)
                break;
        } else if (row_y < 0) {
            break;
        }
        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < 2) {
            column_x = scratch->scan.start_column + scratch->scan.inner_offset;
            x = column_x;
            if (scratch->scan.x_step >= 0) {
                if (column_x >= town_map_column_extent)
                    break;
            } else if (column_x < 0) {
                break;
            }

            scratch->cell_index = grid->maskX &
                (x / 64);
            tile = scratch->cell_index +
                ((grid->maskY & (y / 64)) << grid->shiftX);
            scratch->cell_index = tile;
            if (occupancy[tile] != 0) {
                scratch->x_cell_offset = scratch->scan.inner_offset;
                entry = grid->cell_faces[occupancy[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;;) {
                    TownIndexedSurfaceCell *current = entry;
                    if (scratch->planes[current->plane].x < 0 &&
                        !(current->edge_flags & 1)) {
                        scratch->corners[0].vx = vertices[current->v0].y
                            - scratch->y;
                        scratch->corners[0].vy = vertices[current->v0].z
                            - scratch->z;
                        scratch->corners[1].vx = vertices[current->v2].y
                            - scratch->y;
                        scratch->corners[1].vy = vertices[current->v2].z
                            - scratch->z;
                        scratch->corners[2].vx = vertices[current->v6].y
                            - scratch->y;
                        scratch->corners[2].vy = vertices[current->v6].z
                            - scratch->z;
                        scratch->corners[3].vx = vertices[current->v4].y
                            - scratch->y;
                        scratch->corners[3].vy = vertices[current->v4].z
                            - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            plane_x =
                                (scratch->planes[current->plane].y *
                                 (vertices[current->v0].y -
                                  scratch->y) +
                                 scratch->planes[current->plane].z *
                                 (vertices[current->v0].z -
                                  scratch->z) +
                                 scratch->planes[current->plane].x * vertices[current->v0].x) /
                                scratch->planes[current->plane].x;
                            scratch->x = plane_x;
                            plane_x += scratch->x_cell_offset;
                            scratch->x = plane_x;
                            candidate_x = plane_x;
                            if (candidate_x >= scratch->x_range.bound && candidate_x < scratch->x_range.best)
                                scratch->x_range.best = candidate_x;
                        }
                    }
                    if (current->skip == 1 && (current->edge_flags & 0x80))
                        break;
                    entry++;
                }
            }
            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }
        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }
    if (scratch->x_range.best == 0x7FFF)
        return 0x7FFF;
    return scratch->x_range.base + scratch->x_range.best;
}

/* Finds the greatest cell-plane intersection within the query position's search limit. */
s16 find_greatest_cell_intersection(s32 x, s32 y, s32 z)
{
    s16 query_x = x;
    u16 query_y = y;
    u16 query_z = z;
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    s16 scan_z;
    s16 scan_x;
    s32 block = query_x & -0x40;
    GameWork *global = &g_game_work;
    MapGrid *map;
    u16 *tiles;
    TownMapVector *vertices;

    scan_x = query_x;
    scan_z = query_y;
    map = &global->map;

    scratch->x_range.bound = (query_x - block) + 0x14;
    scratch->x_range.best = 0;
    scratch->x_range.base = block;
    query_y &= 0x3F;
    scratch->y = query_y;
    scratch->z = query_z;
    scratch->planes = map->surface_planes;
    query_x &= 0x3F;
    scratch->x = query_x;
    scratch->base_y = query_y;
    tiles = global->map.cells;
    vertices = map->vertices;

    if (query_x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }

    if (scratch->y >= 0x20) {
        scratch->scan.y_step = 0x40;
    } else {
        scratch->scan.y_step = -0x40;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_z;
    scratch->scan.outer_offset = 0;
    while (scratch->scan.outer_count < 2) {
        scan_z = scratch->scan.start_row + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (scan_z >= town_map_row_extent) {
                break;
            }
        } else if (scan_z < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < 2) {
            s16 tile_x;

            scan_x = scratch->scan.start_column + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0) {
                if (scan_x >= town_map_column_extent) {
                    break;
                }
            } else if (scan_x < 0) {
                break;
            }

            tile_x = map->maskX & (scan_x / 64);
            scratch->cell_index = tile_x;
            scratch->cell_index += (map->maskY & (scan_z / 64)) << map->shiftX;

            if (tiles[scratch->cell_index] != 0) {
                TownIndexedSurfaceCell *cell;

                scratch->x_cell_offset = scratch->scan.inner_offset;
                cell = map->cell_faces[tiles[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;; cell++) {
                    if (scratch->planes[cell->plane].x > 0 &&
                        !(cell->edge_flags & 1)) {
                        s32 plane_x;

                        scratch->corners[0].vx = vertices[cell->v4].y - scratch->y;
                        scratch->corners[0].vy = vertices[cell->v4].z - scratch->z;
                        scratch->corners[1].vx = vertices[cell->v6].y - scratch->y;
                        scratch->corners[1].vy = vertices[cell->v6].z - scratch->z;
                        scratch->corners[2].vx = vertices[cell->v2].y - scratch->y;
                        scratch->corners[2].vy = vertices[cell->v2].z - scratch->z;
                        scratch->corners[3].vx = vertices[cell->v0].y - scratch->y;
                        scratch->corners[3].vy = vertices[cell->v0].z - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {

                            plane_x = (scratch->planes[cell->plane].y * (vertices[cell->v0].y - scratch->y) +
                                scratch->planes[cell->plane].z * (vertices[cell->v0].z - scratch->z) +
                                scratch->planes[cell->plane].x * vertices[cell->v0].x) / scratch->planes[cell->plane].x;
                            scratch->x = plane_x;
                            scratch->x += scratch->x_cell_offset;
                            if (scratch->x_range.bound >= scratch->x &&
                                scratch->x_range.best < scratch->x) {
                                scratch->x_range.best = scratch->x;
                            }
                        }
                    }

                    if (cell->skip == 1 && (cell->edge_flags & 0x80)) {
                        break;
                    }
                }
            }

            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }
        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }

    if (scratch->x_range.best == 0) {
        return 0;
    }
    return scratch->x_range.base + scratch->x_range.best;
}

/* Find the lowest qualifying surface height among neighboring map cells. */
s16 find_lowest_surface_height(s32 world_x, s32 world_y, s32 z)
{
    u16 world_z = z;
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    u16 *grid;
    TownMapVector *vertices;
    s16 scan_x;
    s16 scan_y;
    s32 base_y;
    GameWork *global;
    MapGrid *map;

    scan_x = world_x;
    scan_y = world_y;
    base_y = (s16)(world_y & -0x40);
    scratch->y_range.best = 0x7FFF;
    scratch->y_range.bound = ((s16)world_y - base_y) - 0x14;
    scratch->y_range.base = base_y;
    scratch->x = world_x & 0x3F;
    scratch->z = world_z;
    scratch->y = world_y & 0x3F;
    scratch->base_x = world_x & 0x3F;
    global = &g_game_work;
    map = &global->map;
    scratch->planes = map->surface_planes;
    grid = global->map.cells;
    vertices = map->vertices;

    if (scratch->x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }

    if (scratch->y >= 0x20) {
        scratch->scan.y_step = 0x40;
    } else {
        s32 negative_step;
        negative_step = -0x40;
        scratch->scan.y_step = negative_step;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_y;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < 2) {
        s16 next_y = scratch->scan.start_row + scratch->scan.outer_offset;
        scan_y = next_y;
        if (scratch->scan.y_step >= 0) {
            if (next_y >= town_map_row_extent) {
                break;
            }
        } else if (next_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y_cell_offset = scratch->scan.outer_offset;

        while (scratch->scan.inner_count < 2) {
            s32 column;
            s32 cell_x;
            s32 cell_y;
            s16 next_x = scratch->scan.start_column + scratch->scan.inner_offset;
            scan_x = next_x;
            if (scratch->scan.x_step >= 0) {
                if (next_x >= town_map_column_extent) {
                    break;
                }
            } else if (next_x < 0) {
                break;
            }

            {
                s32 shifted_x;
                shifted_x = scan_x << 16;
                cell_x = shifted_x >> 16;
            }

            if (cell_x < 0) {
                cell_x += 0x3F;
            }
            cell_y = scan_y;
            column = cell_x >> 6;
            scratch->cell_index = map->maskX & column;
            if (cell_y < 0) {
                cell_y += 0x3F;
            }
            scratch->cell_index = (scratch->cell_index + ((s16)(map->maskY & (cell_y >> 6)) << map->shiftX));

            if (grid[scratch->cell_index] != 0) {
                TownIndexedSurfaceCell *record;

                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                record = map->cell_faces[grid[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;;) {
                    if ((scratch->planes[record->plane].y < 0) && !(record->edge_flags & 1)) {
                        s32 height;
                        u32 vertex_index;

                        vertex_index = record->v4;
                        scratch->corners[0].vx = vertices[vertex_index].x - scratch->x;
                        vertex_index = record->v4;
                        scratch->corners[0].vy = vertices[vertex_index].z - scratch->z;
                        vertex_index = record->v6;
                        scratch->corners[1].vx = vertices[vertex_index].x - scratch->x;
                        vertex_index = record->v6;
                        scratch->corners[1].vy = vertices[vertex_index].z - scratch->z;
                        vertex_index = record->v2;
                        scratch->corners[2].vx = vertices[vertex_index].x - scratch->x;
                        vertex_index = record->v2;
                        scratch->corners[2].vy = vertices[vertex_index].z - scratch->z;
                        vertex_index = record->v0;
                        scratch->corners[3].vx = vertices[vertex_index].x - scratch->x;
                        vertex_index = record->v0;
                        scratch->corners[3].vy = vertices[vertex_index].z - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            s16 vertex_x;
                            s16 vertex_z;
                            s32 normal_x;
                            height = ((normal_x = scratch->planes[record->plane].x) * ((vertex_x = vertices[record->v0].x) - scratch->x)
                                      + scratch->planes[record->plane].z * ((vertex_z = vertices[record->v0].z)
                                          - scratch->z)
                                      + scratch->planes[record->plane].y * vertices[record->v0].y) / scratch->planes[record->plane].y;
                            scratch->y = height;
                            scratch->y += scratch->y_cell_offset;
                            if ((scratch->y >= scratch->y_range.bound) && (scratch->y < scratch->y_range.best)) {
                                scratch->y_range.best = scratch->y;
                            }
                        }
                    }

                    if (record->skip != 1 || !(record->edge_flags & 0x80)) {
                        record++;
                        continue;
                    }
                    break;
                }
            }

            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }

        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }

    if (scratch->y_range.best != 0x7FFF) {
        return scratch->y_range.base + scratch->y_range.best;
    }
    return 0x7FFF;
}

/* Returns the highest valid cell height within the scan limit, or zero if none. */
s16 find_highest_valid_cell_height(s32 world_x, s32 world_z, s32 world_y)
{
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    s16 scan_x = world_x;
    s16 scan_z = world_z;
    s16 query_y = world_y;
    s32 z_base;
    s32 tile_mask;
    GameWork *global = &g_game_work;
    MapGrid *map = &global->map;
    u16 *tiles;
    TownMapVector *vertices;

    tile_mask = -0x40;
    z_base = (s32)((u32)(world_z & tile_mask) << 16) >> 16;
    scratch->y_range.bound = ((s16)world_z - z_base) + 0x14;
    scratch->y_range.best = 0;
    scratch->y_range.base = z_base;
    scratch->x = world_x & 0x3F;
    scratch->z = query_y;
    scratch->planes = map->surface_planes;
    scratch->y = world_z & 0x3F;
    scratch->base_x = world_x & 0x3F;
    tiles = global->map.cells;
    vertices = map->vertices;

    if ((world_x & 0x3F) >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = tile_mask;
    }

    if (scratch->y < 0x20) {
        scratch->scan.y_step = -0x40;
    } else {
        scratch->scan.y_step = 0x40;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_z;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < 2) {
        scan_z = scratch->scan.start_row + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (scan_z >= town_map_row_extent) {
                break;
            }
        } else if (scan_z < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y_cell_offset = scratch->scan.outer_offset;

        while (scratch->scan.inner_count < 2) {
            s32 grid_x;
            s32 grid_z;

            scan_x = scratch->scan.start_column + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0) {
                if (scan_x >= town_map_column_extent) {
                    break;
                }
            } else if (scan_x < 0) {
                break;
            }

            grid_x = scan_x;
            scratch->cell_index = map->maskX & (grid_x / 64);

            grid_z = scan_z;
            scratch->cell_index +=
                (s16)(map->maskY & (grid_z / 64)) << map->shiftX;

            if (tiles[scratch->cell_index] != 0) {
                u16 tile_entry;
                TownIndexedSurfaceCell *cell;

                scratch->x =
                    scratch->base_x - scratch->scan.inner_offset;
                tile_entry = tiles[scratch->cell_index];
                cell = map->cell_faces[tile_entry & TOWN_CELL_MODEL_MASK];

                for (;;) {
                    if (scratch->planes[cell->plane].y > 0 &&
                        !(cell->edge_flags & 1)) {
                        s32 cell_height;

                        scratch->corners[0].vx =
                            vertices[cell->v0].x - scratch->x;
                        scratch->corners[0].vy =
                            vertices[cell->v0].z - scratch->z;
                        scratch->corners[1].vx =
                            vertices[cell->v2].x - scratch->x;
                        scratch->corners[1].vy =
                            vertices[cell->v2].z - scratch->z;
                        scratch->corners[2].vx =
                            vertices[cell->v6].x - scratch->x;
                        scratch->corners[2].vy =
                            vertices[cell->v6].z - scratch->z;
                        scratch->corners[3].vx =
                            vertices[cell->v4].x - scratch->x;
                        scratch->corners[3].vy =
                            vertices[cell->v4].z - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            s16 local_x = scratch->x;

                            cell_height =
                                (scratch->planes[cell->plane].x *
                                 (vertices[cell->v0].x - local_x) +
                                 scratch->planes[cell->plane].z *
                                 (vertices[cell->v0].z - scratch->z) +
                                 scratch->planes[cell->plane].y *
                                 vertices[cell->v0].y) /
                                scratch->planes[cell->plane].y;
                            scratch->y = cell_height;
                            scratch->y += scratch->y_cell_offset;
                            if (scratch->y_range.bound >= scratch->y &&
                                scratch->y_range.best < scratch->y) {
                                scratch->y_range.best = scratch->y;
                            }
                        }
                    }

                    if (cell->skip == 1 && (cell->edge_flags & 0x80)) {
                        break;
                    }
                    cell++;
                }
            }

            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }

        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }

    if (scratch->y_range.best == 0) {
        return 0;
    }
    return scratch->y_range.base + scratch->y_range.best;
}
