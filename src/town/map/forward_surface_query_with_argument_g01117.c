/* Forward surface query with argument.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_8008F958, CL:town/func_8008FE64, CL:town/func_80090320, CL:town/func_80090854, CL:town/func_80090D8C, CL:town/func_800912C0, PD:town/engine:800FE480, PD:town/engine:800FE484.
 */
#include "town/map/forward_surface_query_with_argument_g01117.h"
#include "sdk/libc.h"

/* Pass the signed position components and plane output to the height query. */
s16 find_min_qualifying_plane_height_at(const IntVector3 *record, TownMapVector **plane_out) {
    return find_min_qualifying_plane_height(record->x >> 16, record->y >> 16, record->z >> 16, plane_out);
}

/* Pass three signed record components to find_highest_surface_within_range. */
s32 find_highest_surface_within_range_at(const SurfaceQueryPosition *record) {
    return (s16)find_highest_surface_within_range(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Pass three signed record components to find_smallest_surface_x_across_tiles. */
s32 find_smallest_surface_x_at(const SurfaceQueryPosition *record) {
    return (s16)find_smallest_surface_x_across_tiles(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_greatest_cell_intersection_at(const SurfaceQueryPosition *components) {
    return (s16)find_greatest_cell_intersection(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_lowest_surface_height_at(const SurfaceQueryPosition *components) {
    return (s16)find_lowest_surface_height(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Evaluate the three signed components stored in the input record. */
s32 find_highest_valid_cell_height_at(const SurfaceQueryPosition *components) {
    return (s16)find_highest_valid_cell_height(components->x.w.i, components->y.w.i, components->z.w.i);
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
    MapSurfacePlaneScratch *scratch;
    GameWork *globals;
    MapGrid *world;
    u16 *tiles;
    Vec8 *vertices;
    TownMapVector *planes;
    TownIndexedSurfaceCell *face;
    u16 x;
    s16 y;
    TownMapVector **result_plane;
    s32 threshold;
    s32 left_half;
    s32 cell_x_coord;
    s32 cell_y_coord;
    u16 cell;
    u16 local_x;
    u16 local_y;
    s32 height;
    s32 x_step;
    s32 x_sum;
    s32 signed_x;
    u32 scan_x_value;
    u32 query_x_value;
    u32 masked_y;
    u8 flags;
    u32 masked_x;

    query_x_value = query_x + query_y;
    query_x_value -= query_y;
    x = query_x_value;
    y = query_y;
    result_plane = plane_out;
    scratch = (MapSurfacePlaneScratch *)0x1F800000;
    scratch->plane_range.best = 0x400;
    scratch->result = &town_default_surface_plane;
    masked_y = query_y & 0x3F;
    globals = &g_game_work;
    world = &globals->map;
    masked_x = query_x & 0x3F;
    threshold = query_height - 0x14;
    scratch->x = masked_x;
    scratch->y = masked_y;
    scratch->plane_range.threshold = threshold;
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
            scan_x_value = (u32)x_sum + (u32)x_step;
            scan_x_value -= (u32)x_step;
            x = scan_x_value;
            if (x_step >= 0) {
                if ((s16)x_sum >= town_map_column_extent) {
                    break;
                }
            } else {
                signed_x = (s16)x_sum;
                if ((s16)signed_x < 0) {
                    break;
                }
            }
            cell_x_coord = (s16)x;
            cell = world->maskX & (cell_x_coord / 64);
            scratch->lookup.index = cell;
            cell_y_coord = (s16)y;
            cell += (s16)(world->maskY & (cell_y_coord / 64)) << world->shiftX;
            scratch->lookup.index = cell;
            if (tiles[(s16)cell] != 0) {
                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                face = world->cell_faces[(tiles[scratch->lookup.index] & 0x3FFF)];
                while (scratch->planes[face->plane].z < 0) {
                    /* BYTES: The face marker is read as an unsigned byte. Taking it from the flags word adds a halfword load and shift. */
                    if (!(((u8 *)&face->flags)[1] & 1)) {
                        local_x = scratch->x;
                        local_y = scratch->y;

                        memcpy(&scratch->quad[0], &vertices[face->v0].xy, sizeof(vertices[face->v0].xy));
                        scratch->quad[0].vx -= local_x;
                        scratch->quad[0].vy -= local_y;

                        memcpy(&scratch->quad[1], &vertices[face->v2].xy, sizeof(vertices[face->v2].xy));
                        scratch->quad[1].vx -= local_x;
                        scratch->quad[1].vy -= local_y;

                        memcpy(&scratch->quad[2], &vertices[face->v6].xy, sizeof(vertices[face->v6].xy));
                        scratch->quad[2].vx -= local_x;
                        scratch->quad[2].vy -= local_y;

                        memcpy(&scratch->quad[3], &vertices[face->v4].xy, sizeof(vertices[face->v4].xy));
                        scratch->quad[3].vx -= local_x;
                        scratch->quad[3].vy -= local_y;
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
                            scratch->plane_range.candidate = height;
                            if (height >= scratch->plane_range.threshold && height < scratch->plane_range.best) {
                                scratch->plane_range.best = height;
                                scratch->result = &scratch->planes[face->plane];
                            }
                        }
                    }

                    flags = face->flags;
                    if ((flags & 0xF) == 1) {
                        /* BYTES: The face end marker is read as a signed byte. Taking it from the flags word adds a halfword load and shift. */
                        if (((s8 *)&face->flags)[1] < 0) {
                            break;
                        }
                        if (flags & 0xF0) {
                            face += (flags >> 4) + 1;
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
    return (s16)scratch->plane_range.best;
}

/* Find the highest surface at the given position within 20 units above the height. */
s32 find_highest_surface_within_range(s32 world_x, s32 world_y, s16 height) {
    u32 x_sum;
    u16 scan_x = world_x;
    s16 scan_y = world_y;
    MapSurfacePlaneScratch *scratch = (MapSurfacePlaneScratch *)0x1F800000;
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

    scratch->plane_range.best = -0x7FFF;
    map = &global->map;
    scratch->x = offset_x;
    scratch->y = offset_y;
    scratch->plane_range.threshold = height + 0x14;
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
                return (s16)scratch->plane_range.best;
        } else {
            if (row_y < 0)
                return (s16)scratch->plane_range.best;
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
            biased_x = (s16)scan_x;
            if (biased_x < 0)
                biased_x += 0x3F;
            tile_x = (u16)map->maskX & (biased_x >> 6);
            scratch->lookup.index = tile_x;
            biased_y = scan_y;
            tile_index = tile_x + ((s16)(map->maskY & (biased_y / 64)) << map->shiftX);
            scratch->lookup.index = tile_index;

            if (grid[scratch->lookup.index] != 0) {
                TownIndexedSurfaceCell *face;
                TownHeightFace *cell;
                u16 grid_value;
                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                grid_value = grid[scratch->lookup.index];
                cell = map->cell_faces[grid_value & 0x3FFF];
                face = (TownIndexedSurfaceCell *)cell;
                if (!(((u8 *)&face->flags)[1] & 0x40)) {
                    cell--;
                    do {
                        if ((scratch->planes[cell->plane].z > 0) && !(cell->edge_flags & 1)) {
                            memcpy(&scratch->quad[0], &vertices[cell->v4].xy, sizeof(vertices[cell->v4].xy));
                            scratch->quad[0].vx -= scratch->x;
                            scratch->quad[0].vy -= scratch->y;
                            memcpy(&scratch->quad[1], &vertices[cell->v6].xy, sizeof(vertices[cell->v6].xy));
                            scratch->quad[1].vx -= scratch->x;
                            scratch->quad[1].vy -= scratch->y;
                            memcpy(&scratch->quad[2], &vertices[cell->v2].xy, sizeof(vertices[cell->v2].xy));
                            scratch->quad[2].vx -= scratch->x;
                            scratch->quad[2].vy -= scratch->y;
                            memcpy(&scratch->quad[3], &vertices[cell->v0].xy, sizeof(vertices[cell->v0].xy));
                            scratch->quad[3].vx -= scratch->x;
                            scratch->quad[3].vy -= scratch->y;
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
                                scratch->plane_range.candidate = result / normal_z;
                                if (scratch->plane_range.threshold >= scratch->plane_range.candidate &&
                                    scratch->plane_range.best < scratch->plane_range.candidate)
                                scratch->plane_range.best = scratch->plane_range.candidate;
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
    return (s16)scratch->plane_range.best;
}

/* Finds the smallest eligible surface X coordinate across neighboring grid tiles. */
s16 find_smallest_surface_x_across_tiles(s32 query_x, s32 query_y, s32 query_z)
{
    MapSurfaceXScratch *scratch;
    MapGrid *grid;
    u16 *occupancy;
    GameWork *grid_data;
    TownMapVector *vertices;
    TownIndexedSurfaceCell *entry;
    TownMapVector *plane;
    TownMapVector *vertex;
    s16 block_base;
    s16 tile;
    s16 candidate_x;
    s16 x;
    u16 y;
    s32 row_y;
    s32 plane_x;
    s16 column_x;

    x = query_x;
    y = query_y;
    scratch = (MapSurfaceXScratch *)0x1F800000;
    scratch->query.search.range.best = 0x7FFF;
    block_base = query_x & ~0x3F;
    scratch->query.search.range.base = block_base;
    scratch->query.search.range.bound = (s16)query_x - block_base - 0x14;
    scratch->query.y = query_y & 0x3F;
    scratch->query.z = query_z;
    grid_data = &g_game_work;
    grid = &grid_data->map;
    scratch->query.result = query_x & 0x3F;
    query_x &= 0x3F;
    scratch->query.base_y = query_y & 0x3F;
    scratch->planes = grid->surface_planes;
    occupancy = grid_data->map.cells;
    vertices = grid->vertices;
    if (query_x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }
    if ((s16)scratch->query.y >= 0x20) {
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
            if ((s16)row_y >= town_map_row_extent)
                break;
        } else if ((s16)row_y < 0) {
            break;
        }
        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->query.y = scratch->query.base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < 2) {
            column_x = scratch->scan.start_column + scratch->scan.inner_offset;
            x = column_x;
            if (scratch->scan.x_step >= 0) {
                if ((s16)column_x >= town_map_column_extent)
                    break;
            } else if ((s16)column_x < 0) {
                break;
            }

            scratch->lookup.index = grid->maskX &
                ((s16)x / 64);
            tile = scratch->lookup.index +
                ((s16)(grid->maskY & ((s16)y / 64)) << grid->shiftX);
            scratch->lookup.index = tile;
            if (occupancy[tile] != 0) {
                scratch->query.search.inner_offset = scratch->scan.inner_offset;
                entry = grid->cell_faces[occupancy[scratch->lookup.index] & 0x3FFF];
                for (;;) {
                    TownIndexedSurfaceCell *current = entry;
                    /* BYTES: Reading the flag byte directly preserves the byte load. Shifting the flags reads the whole halfword first. */
                    if (scratch->planes[current->plane].x < 0 &&
                        !(((u8 *)&current->flags)[1] & 1)) {
                        scratch->quad[0].y = vertices[current->v0].y
                            - scratch->query.y;
                        scratch->quad[0].z = vertices[current->v0].z
                            - scratch->query.z;
                        scratch->quad[1].y = vertices[current->v2].y
                            - scratch->query.y;
                        scratch->quad[1].z = vertices[current->v2].z
                            - scratch->query.z;
                        scratch->quad[2].y = vertices[current->v6].y
                            - scratch->query.y;
                        scratch->quad[2].z = vertices[current->v6].z
                            - scratch->query.z;
                        scratch->quad[3].y = vertices[current->v4].y
                            - scratch->query.y;
                        scratch->quad[3].z = vertices[current->v4].z
                            - scratch->query.z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            /* BYTES: Integer address arithmetic keeps the face index and plane-table base in their original temporaries before scaling the index. */
                            plane = (TownMapVector *)(current->plane * sizeof(*scratch->planes) +
                                                      (unsigned long)scratch->planes);
                            vertex = (TownMapVector *)(current->v0 * sizeof(*vertices) + (unsigned long)vertices);
                            plane_x =
                                (plane->y *
                                 (vertex->y -
                                  (s16)scratch->query.y) +
                                 plane->z *
                                 (vertex->z -
                                  (s16)scratch->query.z) +
                                 plane->x * vertex->x) /
                                plane->x;
                            scratch->query.result = plane_x;
                            plane_x += scratch->query.search.inner_offset;
                            scratch->query.result = plane_x;
                            candidate_x = plane_x;
                            if (candidate_x >= scratch->query.search.range.bound && candidate_x < scratch->query.search.range.best)
                                scratch->query.search.range.best = candidate_x;
                        }
                    }
                    if ((current->flags & 0x80FF) == 0x8001)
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
    if (scratch->query.search.range.best == 0x7FFF)
        return 0x7FFF;
    return (s16)((u16)scratch->query.search.range.base + (u16)scratch->query.search.range.best);
}

/* Finds the greatest cell-plane intersection within the query position's search limit. */
s32 find_greatest_cell_intersection(query_x, query_y, query_z)
s16 query_x;
u16 query_y;
u16 query_z;
{
    MapSurfaceXScratch *scratch = (MapSurfaceXScratch *)0x1F800000;
    s16 scan_z;
    s16 scan_x;
    s32 block = (s16)(query_x & -0x40);
    GameWork *global = &g_game_work;
    MapGrid *map;
    u16 *tiles;
    TownMapVector *vertices;

    scan_x = query_x;
    scan_z = query_y;
    map = &global->map;

    scratch->query.search.range.bound = ((s16)query_x - block) + 0x14;
    scratch->query.search.range.best = 0;
    scratch->query.search.range.base = block;
    query_y &= 0x3F;
    scratch->query.y = query_y;
    scratch->query.z = query_z;
    scratch->planes = map->surface_planes;
    query_x &= 0x3F;
    scratch->query.result = query_x;
    scratch->query.base_y = query_y;
    tiles = global->map.cells;
    vertices = map->vertices;

    if (query_x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }

    if ((s16)scratch->query.y >= 0x20) {
        s32 positive_step;

        positive_step = 0x40;
        scratch->scan.y_step = positive_step;
    } else {
        register s32 negative_step;

        negative_step = -0x40;
        scratch->scan.y_step = negative_step;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_z;
    scratch->scan.outer_offset = 0;
    while (scratch->scan.outer_count < 2) {
        {
            s16 next_z = scratch->scan.start_row + scratch->scan.outer_offset;

            scan_z = next_z;
            if (scratch->scan.y_step >= 0) {
                if (next_z >= town_map_row_extent) {
                    break;
                }
            } else if (next_z < 0) {
                break;
            }
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->query.y = scratch->query.base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < 2) {
            {
                s16 next_x = scratch->scan.start_column + scratch->scan.inner_offset;

                scan_x = next_x;
                if (scratch->scan.x_step >= 0) {
                    if (next_x >= town_map_column_extent) {
                        break;
                    }
                } else if (next_x < 0) {
                    break;
                }
            }

            {
                s16 tile_x;
                u16 tile_index;
                s32 signed_x;
                s32 shifted_x;

                shifted_x = (s32)((u32)(u16)scan_x << 16);
                signed_x = shifted_x >> 16;
                tile_x = map->maskX & (signed_x / 64);
                scratch->lookup.index = tile_x;
                tile_index = tile_x +
                    ((s16)(map->maskY & (scan_z / 64)) << map->shiftX);
                scratch->lookup.index = tile_index;

                if (tiles[scratch->lookup.index] != 0) {
                    TownIndexedSurfaceCell *cell;
                    u16 tile_value;
                    s32 vertex_delta;

                    scratch->query.search.inner_offset = scratch->scan.inner_offset;
                    tile_value = tiles[scratch->lookup.index];
                    cell = map->cell_faces[tile_value & 0x3FFF];
                    for (;;) {
                        if (scratch->planes[cell->plane].x > 0 &&
                            !(((u8 *)&cell->flags)[1] & 1)) {
                            s32 plane_x;

                            vertex_delta = (u16)vertices[cell->v4].y;
                            vertex_delta -= scratch->query.y;
                            scratch->quad[0].y = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v4].z;
                            vertex_delta -= scratch->query.z;
                            scratch->quad[0].z = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v6].y;
                            vertex_delta -= scratch->query.y;
                            scratch->quad[1].y = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v6].z;
                            vertex_delta -= scratch->query.z;
                            scratch->quad[1].z = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v2].y;
                            vertex_delta -= scratch->query.y;
                            scratch->quad[2].y = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v2].z;
                            vertex_delta -= scratch->query.z;
                            scratch->quad[2].z = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v0].y;
                            vertex_delta -= scratch->query.y;
                            scratch->quad[3].y = vertex_delta;
                            vertex_delta = (u16)vertices[cell->v0].z;
                            vertex_delta -= scratch->query.z;
                            scratch->quad[3].z = vertex_delta;

                            if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                                u16 plane_index = cell->plane;
                                u16 vertex_index = cell->v0;
                                register TownMapVector *plane;
                                register TownMapVector *vertex;
                                s32 delta_y;
                                s32 delta_z;
                                s32 y_product;
                                s32 z_product;
                                s32 x_product;

                                /* BYTES: Integer address arithmetic keeps the face index and plane-table base in their original temporaries before scaling the index. */
                                plane = (TownMapVector *)(plane_index * sizeof(*scratch->planes) +
                                                          (unsigned long)scratch->planes);
                                vertex = (TownMapVector *)(vertex_index * sizeof(*vertices) +
                                                           (unsigned long)vertices);
                                delta_y = vertex->y - (s16)scratch->query.y;
                                delta_z = vertex->z - (s16)scratch->query.z;
                                y_product = plane->y * delta_y;
                                z_product = plane->z * delta_z;
                                x_product = plane->x * vertex->x;
                                plane_x = (y_product + z_product + x_product) / plane->x;
                                scratch->query.result = plane_x;
                                scratch->query.result += scratch->query.search.inner_offset;
                                if (scratch->query.search.range.bound >= scratch->query.result &&
                                    scratch->query.search.range.best < scratch->query.result) {
                                    scratch->query.search.range.best = scratch->query.result;
                                }
                            }
                        }

                        {
                            s32 end_flags;
                            end_flags = cell->flags & 0x80FF;
                            if (end_flags != 0x8001) {
                                cell++;
                            } else {
                                break;
                            }
                        }
                    }
                }
            }

            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }
        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }

    if (scratch->query.search.range.best == 0) {
        return 0;
    }
    return (s16)((u16)scratch->query.search.range.base + (u16)scratch->query.search.range.best);
}

/* Find the lowest qualifying surface height among neighboring map cells. */
s32 find_lowest_surface_height(world_x, world_y, world_z)
s32 world_x;
s32 world_y;
u16 world_z;
{
    MapSurfaceHeightScratch *scratch = (MapSurfaceHeightScratch *)0x1F800000;
    u16 *grid;
    TownMapVector *vertices;
    register s16 scan_x;
    s16 scan_y;
    s32 base_y;
    GameWork *global;
    MapGrid *map;

    scan_x = world_x;
    scan_y = world_y;
    base_y = (s16)(world_y & -0x40);
    scratch->height_range.best = 0x7FFF;
    scratch->height_range.bound = ((s16)world_y - base_y) - 0x14;
    scratch->height_range.base = base_y;
    scratch->query_x = world_x & 0x3F;
    scratch->query_z = world_z;
    scratch->candidate_height = world_y & 0x3F;
    scratch->tile_query_x = world_x & 0x3F;
    global = &g_game_work;
    map = &global->map;
    scratch->planes = map->surface_planes;
    grid = global->map.cells;
    vertices = map->vertices;

    if (scratch->query_x >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = -0x40;
    }

    if ((s16)scratch->candidate_height >= 0x20) {
        scratch->scan.y_step = 0x40;
    } else {
        register s32 negative_step;
        negative_step = -0x40;
        scratch->scan.y_step = negative_step;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_column = scan_x;
    scratch->scan.start_row = scan_y;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < 2) {
        s32 next_y = scratch->scan.start_row + (u16)scratch->scan.outer_offset;
        scan_y = next_y;
        if (scratch->scan.y_step >= 0) {
            if ((s16)next_y >= town_map_row_extent) {
                break;
            }
        } else if ((s16)next_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->cell_row_offset = scratch->scan.outer_offset;

        while (scratch->scan.inner_count < 2) {
            s32 next_x = scratch->scan.start_column + (u16)scratch->scan.inner_offset;
            scan_x = next_x;
            if (scratch->scan.x_step >= 0) {
                if ((s16)next_x >= town_map_column_extent) {
                    break;
                }
            } else if ((s16)next_x < 0) {
                break;
            }

            {
                s32 cell_x;
                s32 cell_y;
                u16 cell;
                {
                    register s32 shifted_x;
                    shifted_x = ((s32)scan_x) << 16;
                    cell_x = shifted_x >> 16;
                }

                if (cell_x < 0) {
                    cell_x += 0x3F;
                }
                cell_y = scan_y;
                {
                    u16 x_mask;
                    s32 column;
                    x_mask = map->maskX;
                    column = cell_x >> 6;
                    scratch->lookup.index = x_mask & column;
                }
                if (cell_y < 0) {
                    cell_y += 0x3F;
                }
                cell = scratch->lookup.index + ((s16)(map->maskY & (cell_y >> 6)) << map->shiftX);
                scratch->lookup.index = cell;

                if (grid[scratch->lookup.index] != 0) {
                    TownIndexedSurfaceCell *record;
                    u16 grid_value;

                    scratch->query_x = scratch->tile_query_x - scratch->scan.inner_offset;
                    grid_value = grid[scratch->lookup.index];
                    record = map->cell_faces[grid_value & 0x3FFF];
                    for (;;) {
                        if ((scratch->planes[record->plane].y < 0) && !(((u8 *)&record->flags)[1] & 1)) {
                            s32 height;
                            u32 vertex_index;

                            vertex_index = record->v4;
                            scratch->quad[0] = ((s16)(vertices[vertex_index].x)) - *&scratch->query_x;
                            vertex_index = record->v4;
                            scratch->quad[1] = ((s16)(vertices[vertex_index].z)) - *&scratch->query_z;
                            vertex_index = record->v6;
                            scratch->quad[2] = ((s16)(vertices[vertex_index].x)) - *&scratch->query_x;
                            vertex_index = record->v6;
                            scratch->quad[3] = ((s16)(vertices[vertex_index].z)) - *&scratch->query_z;
                            vertex_index = record->v2;
                            scratch->quad[4] = ((s16)(vertices[vertex_index].x)) - *&scratch->query_x;
                            vertex_index = record->v2;
                            scratch->quad[5] = ((s16)(vertices[vertex_index].z)) - *&scratch->query_z;
                            vertex_index = record->v0;
                            scratch->quad[6] = ((s16)(vertices[vertex_index].x)) - *&scratch->query_x;
                            vertex_index = record->v0;
                            scratch->quad[7] = ((s16)(vertices[vertex_index].z)) - *&scratch->query_z;

                            if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                                {
                                    s16 vertex_coord;
                                    s32 normal_x;
                                    height = ((normal_x = scratch->planes[record->plane].x) * ((vertex_coord = vertices[record->v0].x) - (s16)scratch->query_x)
                                              + scratch->planes[record->plane].z * ((vertex_coord = vertices[record->v0].z)
                                                  - scratch->query_z)
                                              + scratch->planes[record->plane].y * vertices[record->v0].y) / scratch->planes[record->plane].y;
                                }
                                scratch->candidate_height = height;
                                scratch->candidate_height += scratch->cell_row_offset;
                                if ((scratch->candidate_height >= scratch->height_range.bound) && (scratch->candidate_height < scratch->height_range.best)) {
                                    scratch->height_range.best = scratch->candidate_height;
                                }
                            }
                        }

                        {
                            u16 flags;
                            flags = record->flags & 0x80FF;
                            if (flags != 0x8001) {
                                record++;
                                continue;
                            }
                        }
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

    if (scratch->height_range.best != 0x7FFF) {
        return (s16)(scratch->height_range.base + scratch->height_range.best);
    }
    return 0x7FFF;
}

/* Returns the highest valid cell height within the scan limit, or zero if none. */
s32 find_highest_valid_cell_height(s32 world_x, s32 world_z, s32 world_y)
{
    MapSurfaceHeightScratch *scratch = (MapSurfaceHeightScratch *)0x1F800000;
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
    scratch->height_range.bound = ((s16)world_z - z_base) + 0x14;
    scratch->height_range.best = 0;
    scratch->height_range.base = z_base;
    scratch->query_x = world_x & 0x3F;
    scratch->query_z = query_y;
    scratch->planes = map->surface_planes;
    scratch->candidate_height = world_z & 0x3F;
    scratch->tile_query_x = world_x & 0x3F;
    tiles = global->map.cells;
    vertices = map->vertices;

    if ((world_x & 0x3F) >= 0x20) {
        scratch->scan.x_step = 0x40;
    } else {
        scratch->scan.x_step = tile_mask;
    }

    if (scratch->candidate_height < 0x20) {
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
        scratch->cell_row_offset = scratch->scan.outer_offset;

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
            scratch->lookup.index = map->maskX & (grid_x / 64);

            grid_z = scan_z;
            scratch->lookup.index +=
                (s16)(map->maskY & (grid_z / 64)) << map->shiftX;

            if (tiles[scratch->lookup.index] != 0) {
                u16 tile_entry;
                TownIndexedSurfaceCell *cell;

                scratch->query_x =
                    scratch->tile_query_x - scratch->scan.inner_offset;
                tile_entry = tiles[scratch->lookup.index];
                cell = map->cell_faces[tile_entry & 0x3FFF];

                for (;;) {
                    if (scratch->planes[cell->plane].y > 0 &&
                        !(((u8 *)&cell->flags)[1] & 1)) {
                        s32 cell_height;

                        scratch->quad[0] =
                            vertices[cell->v0].x - (u16)scratch->query_x;
                        scratch->quad[1] =
                            vertices[cell->v0].z - scratch->query_z;
                        scratch->quad[2] =
                            vertices[cell->v2].x - (u16)scratch->query_x;
                        scratch->quad[3] =
                            vertices[cell->v2].z - scratch->query_z;
                        scratch->quad[4] =
                            vertices[cell->v6].x - (u16)scratch->query_x;
                        scratch->quad[5] =
                            vertices[cell->v6].z - scratch->query_z;
                        scratch->quad[6] =
                            vertices[cell->v4].x - (u16)scratch->query_x;
                        scratch->quad[7] =
                            vertices[cell->v4].z - scratch->query_z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            s16 local_x = scratch->query_x;

                            cell_height =
                                (scratch->planes[cell->plane].x *
                                 (vertices[cell->v0].x - local_x) +
                                 scratch->planes[cell->plane].z *
                                 (vertices[cell->v0].z - scratch->query_z) +
                                 scratch->planes[cell->plane].y *
                                 vertices[cell->v0].y) /
                                scratch->planes[cell->plane].y;
                            scratch->candidate_height = cell_height;
                            scratch->candidate_height += scratch->cell_row_offset;
                            if (scratch->height_range.bound >= scratch->candidate_height &&
                                scratch->height_range.best < scratch->candidate_height) {
                                scratch->height_range.best = scratch->candidate_height;
                            }
                        }
                    }

                    if ((cell->flags & 0x80FF) == 0x8001) {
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

    if (scratch->height_range.best == 0) {
        return 0;
    }
    return (s16)((u16)scratch->height_range.base + (u16)scratch->height_range.best);
}
