#include "engine/graphics/lit_mesh.h"
#include "town/map/map_surface_queries.h"
#include "dungeon/level/movement_limits.h"
#include "sdk/libc.h"

/* Pass the signed position components and plane output to the height query. */
s16 find_min_qualifying_plane_height_at(const IntVector3 *record, SVECTOR **plane_out) {
    return find_min_qualifying_plane_height(record->x >> 16, record->y >> 16, record->z >> 16, plane_out);
}

/* Pass three signed record components to find_lowest_surface_within_range. */
s32 find_lowest_surface_within_range_at(const FixedVector3 *record) {
    return find_lowest_surface_within_range(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Pass three signed record components to find_smallest_surface_x_across_tiles. */
s32 find_smallest_surface_x_at(const FixedVector3 *record) {
    return find_smallest_surface_x_across_tiles(record->x.w.i, record->y.w.i, record->z.w.i);
}

/* Use the integer parts of the position to find the greatest qualifying wall X. */
s32 find_greatest_cell_intersection_at(const FixedVector3 *components) {
    return find_greatest_cell_intersection(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Use the integer parts of the position to find the smallest qualifying wall Y. */
s32 find_smallest_surface_y_at(const FixedVector3 *components) {
    return find_smallest_surface_y_across_tiles(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Use the integer parts of the position to find the greatest qualifying wall Y. */
s32 find_greatest_surface_y_at(const FixedVector3 *components) {
    return find_greatest_surface_y_across_tiles(components->x.w.i, components->y.w.i, components->z.w.i);
}

/* Sets the map's width and height in world units from its cell-count shifts. */
void update_map_world_extents(void) {
    GameWork *work = &g_game_work;
    MapGrid *map = &work->map;

    town_map_column_extent = TILE_SIZE << map->shiftX;
    town_map_row_extent = TILE_SIZE << map->shiftY;
}

/* Z grows downwards. Look for the smallest floor Z or the largest ceiling Z
 * at the probe's XY, subject to a one-sided height limit. */
enum TownHeightSearch {
    TOWN_SEARCH_FLOOR,
    TOWN_SEARCH_CEILING
};

enum {
    TOWN_HEIGHT_REACH = 20,
    TOWN_NO_FLOOR = 1024,
    TOWN_NO_CEILING = -0x7FFF,
    TOWN_CELLS_PER_AXIS = 2,

    TOWN_NO_CEILING_LIST = 0x40,
    TOWN_LAST_IN_GROUP = 1
};

/* Two by two tiles: the containing one and its nearer neighbours in X, in Y and
 * diagonally. At the midpoint the step is positive. */
static __inline__ void begin_height_scan(ScratchQuad *scratch, s16 x, s16 y) {
    if (scratch->x >= TILE_SIZE / 2) {
        scratch->scan.x_step = TILE_SIZE;
    } else {
        scratch->scan.x_step = -TILE_SIZE;
    }
    if (scratch->y < TILE_SIZE / 2) {
        scratch->scan.y_step = -TILE_SIZE;
    } else {
        scratch->scan.y_step = TILE_SIZE;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_x = x;
    scratch->scan.start_y = y;
    scratch->scan.outer_offset = 0;
}

/* Solve the plane through the first vertex for Z at the query point. Divide the full
 * numerator once to round towards zero only at the end. */
static __inline__ s32 plane_z_at_point(const ScratchQuad *scratch, const SVECTOR *normal,
                                       const MapVertex *v0) {
    return (normal->vx * (v0->xy.parts.x - scratch->x) + normal->vy * (v0->xy.parts.y - scratch->y) +
            normal->vz * v0->z) /
           normal->vz;
}

/* Copy the packed vertex XY to the corner, then subtract the probe coordinates. */
#define SET_HEIGHT_CORNER(corner, vertex, query_x, query_y) \
    { \
        memcpy(&(corner), &(vertex).xy.word, sizeof((vertex).xy.word)); \
        (corner).vx -= (query_x); \
        (corner).vy -= (query_y); \
    }

/* The angle test takes vectors from the probe to the corners in perimeter
 * order. Downward normals need the opposite winding. */
static __inline__ s32 floor_covers_xy(ScratchQuad *scratch, const MapVertex *vertices,
                                      const LitMeshFace *face) {
    s16 local_x = scratch->x;
    s16 local_y = scratch->y;

    SET_HEIGHT_CORNER(scratch->corners[0], vertices[face->vertex_indices[0]], local_x, local_y);
    SET_HEIGHT_CORNER(scratch->corners[1], vertices[face->vertex_indices[1]], local_x, local_y);
    SET_HEIGHT_CORNER(scratch->corners[2], vertices[face->vertex_indices[3]], local_x, local_y);
    SET_HEIGHT_CORNER(scratch->corners[3], vertices[face->vertex_indices[2]], local_x, local_y);
    return check_scratch_quad_half_turn_gaps(scratch);
}

static __inline__ s32 ceiling_covers_xy(ScratchQuad *scratch, const MapVertex *vertices,
                                        const TownCeilingFace *face) {
    SET_HEIGHT_CORNER(scratch->corners[0], vertices[face->vertex_indices[2]], scratch->x, scratch->y);
    SET_HEIGHT_CORNER(scratch->corners[1], vertices[face->vertex_indices[3]], scratch->x, scratch->y);
    SET_HEIGHT_CORNER(scratch->corners[2], vertices[face->vertex_indices[1]], scratch->x, scratch->y);
    SET_HEIGHT_CORNER(scratch->corners[3], vertices[face->vertex_indices[0]], scratch->x, scratch->y);
    return check_scratch_quad_half_turn_gaps(scratch);
}

#undef SET_HEIGHT_CORNER

static __inline__ void scan_floor_faces(ScratchQuad *scratch, const MapGrid *map,
                                        const u16 *tiles, const MapVertex *vertices) {
    const LitMeshFace *face;

    scratch->x = scratch->base_x - scratch->scan.inner_offset;
    face = map->cell_faces[(tiles[scratch->cell_index] & TOWN_CELL_MODEL_MASK)];

    /* Stop at the first normal that does not point upwards. */
    while (scratch->planes[face->normal_uv2.halves.normal_index].vz < 0) {
        if (!(face->uv3_flags.parts.flags & LIT_FACE_BLEND) &&
            floor_covers_xy(scratch, vertices, face)) {
            scratch->plane_height = plane_z_at_point(scratch, &scratch->planes[face->normal_uv2.halves.normal_index],
                                                     &vertices[face->vertex_indices[0]]);

            /* Equal heights keep the first normal. */
            if (scratch->plane_height >= scratch->plane_threshold &&
                scratch->plane_height < scratch->plane_best) {
                scratch->plane_best = scratch->plane_height;
                scratch->result = &scratch->planes[face->normal_uv2.halves.normal_index];
            }
        }

        /* Even an excluded face can end the list or skip extra faces. */
        if ((face->uv3_flags.parts.group_counts & LIT_GROUP_COUNT_MASK) == TOWN_LAST_IN_GROUP) {
            if (face->uv3_flags.parts.flags < 0) { /* Bit 7 marks the last face. */
                break;
            }
            if (face->uv3_flags.parts.group_counts & LIT_FACES_BEHIND_MASK) {
                s32 extra_faces = face->uv3_flags.parts.group_counts >> LIT_FACES_BEHIND_SHIFT;

                face += extra_faces + 1;
                continue;
            }
        }
        face++;
    }
}

static __inline__ void scan_ceiling_faces(ScratchQuad *scratch, const MapGrid *map,
                                          const u16 *grid, const MapVertex *vertices) {
    LitMeshFace *faces;
    TownCeilingFace *face;

    scratch->x = scratch->base_x - scratch->scan.inner_offset;

    /* The ceilings stand before the first face, in a record of their own. */
    faces = map->cell_faces[grid[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
    face = (TownCeilingFace *)faces;
    if (faces->uv3_flags.parts.flags & TOWN_NO_CEILING_LIST) {
        return;
    }

    for (face--;; face--) {
        if (scratch->planes[face->normal_index].vz > 0 &&
            !(face->flags & TOWN_CEILING_EXCLUDED) &&
            ceiling_covers_xy(scratch, vertices, face)) {
            scratch->plane_height =
                plane_z_at_point(scratch, &scratch->planes[face->normal_index], &vertices[face->vertex_indices[0]]);
            if (scratch->plane_height <= scratch->plane_threshold &&
                scratch->plane_height > scratch->plane_best) {
                scratch->plane_best = scratch->plane_height;
            }
        }
        if (face->flags < 0) { /* Bit 7 marks the last face. */
            break;
        }
    }
}

static __inline__ void search_height_cells(ScratchQuad *scratch, s16 scan_x, s16 scan_y,
                                           s16 height, enum TownHeightSearch search) {
    GameWork *game_work = &g_game_work;
    MapGrid *map = &game_work->map;
    const u16 *grid;
    const MapVertex *vertices;

    /* scan_x and scan_y locate a tile in the world. The face tests
     * use the original point relative to that tile, even across an edge. */
    scratch->x = scan_x & (TILE_SIZE - 1);
    scratch->y = scan_y & (TILE_SIZE - 1);
    scratch->plane_threshold = search == TOWN_SEARCH_FLOOR
                                   ? height - TOWN_HEIGHT_REACH
                                   : height + TOWN_HEIGHT_REACH;
    scratch->base_x = scratch->x;
    scratch->base_y = scratch->y;
    scratch->planes = map->surface_planes;
    grid = map->cells;
    vertices = map->vertices;

    begin_height_scan(scratch, scan_x, scan_y);

    while (scratch->scan.outer_count < TOWN_CELLS_PER_AXIS) {
        /* Check only the boundary in the direction of travel. */
        scan_y = scratch->scan.start_y + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0 ? scan_y >= town_map_row_extent : scan_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;

        while (scratch->scan.inner_count < TOWN_CELLS_PER_AXIS) {
            scan_x = scratch->scan.start_x + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0 ? scan_x >= town_map_column_extent : scan_x < 0) {
                break;
            }

            /* Test the entire cell word before stripping the two drawing flags. */
            scratch->cell_index = map->maskX & (scan_x / TILE_SIZE);
            scratch->cell_index += (map->maskY & (scan_y / TILE_SIZE)) << map->shiftX;
            if (grid[scratch->cell_index] != 0) {
                if (search == TOWN_SEARCH_FLOOR) {
                    scan_floor_faces(scratch, map, grid, vertices);
                } else {
                    scan_ceiling_faces(scratch, map, grid, vertices);
                }
            }

            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }

        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }
}

/* Choose the highest floor no more than 20 units above the probe.
 * On a miss the caller gets TOWN_NO_FLOOR and the default normal. */
s32 find_min_qualifying_plane_height(u32 query_x, u32 query_y, s16 query_height, SVECTOR **plane_out) {
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;

    scratch->plane_best = TOWN_NO_FLOOR;
    scratch->result = &town_default_surface_plane;
    search_height_cells(scratch, query_x, query_y, query_height, TOWN_SEARCH_FLOOR);

    *plane_out = scratch->result;
    return (s16)scratch->plane_best;
}

/* Choose the lowest ceiling no more than 20 units below the probe.
 * A miss leaves TOWN_NO_CEILING in place. */
s16 find_lowest_surface_within_range(s32 world_x, s32 world_y, s16 height) {
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;

    scratch->plane_best = TOWN_NO_CEILING;
    search_height_cells(scratch, world_x, world_y, height, TOWN_SEARCH_CEILING);
    return scratch->plane_best;
}

/* Return the smallest X at least query X minus 20 where a nearby unblended face pointing toward negative X covers
 * the given Y and Z, or 0x7FFF. */
s16 find_smallest_surface_x_across_tiles(s32 query_x, s32 query_y, s32 query_z) {
    ScratchQuad *scratch;
    MapGrid *grid;
    u16 *cell_entries;
    GameWork *game_work;
    MapVertex *vertices;
    LitMeshFace *face;
    s16 block_base;
    s16 cell_index;
    s16 candidate_x;
    s16 x;
    s16 y;
    s16 row_y;
    s32 plane_x;
    s16 column_x;

    x = query_x;
    y = query_y;
    scratch = (ScratchQuad *)0x1F800000;
    scratch->x_range.best = TOWN_NO_WALL_X;
    block_base = query_x & -TILE_SIZE;
    scratch->x_range.base = block_base;
    scratch->x_range.bound = (s16)query_x - block_base - TOWN_WALL_MARGIN;
    scratch->y = query_y & (TILE_SIZE - 1);
    scratch->z = query_z;
    game_work = &g_game_work;
    grid = &game_work->map;
    scratch->x = query_x & (TILE_SIZE - 1);
    query_x &= TILE_SIZE - 1;
    scratch->base_y = query_y & (TILE_SIZE - 1);
    scratch->planes = grid->surface_planes;
    cell_entries = grid->cells;
    vertices = grid->vertices;
    if (query_x >= TILE_SIZE / 2) {
        scratch->scan.x_step = TILE_SIZE;
    } else {
        scratch->scan.x_step = -TILE_SIZE;
    }
    if (scratch->y >= TILE_SIZE / 2) {
        s32 y_step_pos = TILE_SIZE;
        scratch->scan.y_step = y_step_pos;
    } else {
        s32 y_step_neg = -TILE_SIZE;
        scratch->scan.y_step = y_step_neg;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_x = x;
    scratch->scan.start_y = y;
    scratch->scan.outer_offset = 0;
    while (scratch->scan.outer_count < TOWN_CELLS_PER_AXIS) {
        row_y = scratch->scan.start_y + (u16)scratch->scan.outer_offset;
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
        while (scratch->scan.inner_count < TOWN_CELLS_PER_AXIS) {
            column_x = scratch->scan.start_x + scratch->scan.inner_offset;
            x = column_x;
            if (scratch->scan.x_step >= 0) {
                if (column_x >= town_map_column_extent)
                    break;
            } else if (column_x < 0) {
                break;
            }

            scratch->cell_index = grid->maskX &
                                  (x / TILE_SIZE);
            cell_index = scratch->cell_index +
                         ((grid->maskY & (y / TILE_SIZE)) << grid->shiftX);
            scratch->cell_index = cell_index;
            if (cell_entries[cell_index] != 0) {
                scratch->x_cell_offset = scratch->scan.inner_offset;
                face = grid->cell_faces[cell_entries[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;;) {
                    LitMeshFace *current_face = face;
                    if (scratch->planes[current_face->normal_uv2.halves.normal_index].vx < 0 &&
                        !(current_face->uv3_flags.parts.flags & LIT_FACE_BLEND)) {
                        scratch->corners[0].vx = vertices[current_face->vertex_indices[0]].xy.parts.y -
                                                 scratch->y;
                        scratch->corners[0].vy = vertices[current_face->vertex_indices[0]].z -
                                                 scratch->z;
                        scratch->corners[1].vx = vertices[current_face->vertex_indices[1]].xy.parts.y -
                                                 scratch->y;
                        scratch->corners[1].vy = vertices[current_face->vertex_indices[1]].z -
                                                 scratch->z;
                        scratch->corners[2].vx = vertices[current_face->vertex_indices[3]].xy.parts.y -
                                                 scratch->y;
                        scratch->corners[2].vy = vertices[current_face->vertex_indices[3]].z -
                                                 scratch->z;
                        scratch->corners[3].vx = vertices[current_face->vertex_indices[2]].xy.parts.y -
                                                 scratch->y;
                        scratch->corners[3].vy = vertices[current_face->vertex_indices[2]].z -
                                                 scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            plane_x = (scratch->planes[current_face->normal_uv2.halves.normal_index].vy *
                                           (vertices[current_face->vertex_indices[0]].xy.parts.y - scratch->y) +
                                       scratch->planes[current_face->normal_uv2.halves.normal_index].vz *
                                           (vertices[current_face->vertex_indices[0]].z - scratch->z) +
                                       scratch->planes[current_face->normal_uv2.halves.normal_index].vx *
                                           vertices[current_face->vertex_indices[0]].xy.parts.x) /
                                      scratch->planes[current_face->normal_uv2.halves.normal_index].vx;
                            scratch->x = plane_x;
                            plane_x += scratch->x_cell_offset;
                            scratch->x = plane_x;
                            candidate_x = plane_x;
                            if (candidate_x >= scratch->x_range.bound && candidate_x < scratch->x_range.best)
                                scratch->x_range.best = candidate_x;
                        }
                    }
                    if ((current_face->uv3_flags.halves.counts_flags & TOWN_FACE_END_MASK) == TOWN_FACE_END)
                        break;
                    face++;
                }
            }
            scratch->scan.inner_count++;
            scratch->scan.inner_offset += scratch->scan.x_step;
        }
        scratch->scan.outer_count++;
        scratch->scan.outer_offset += scratch->scan.y_step;
    }
    if (scratch->x_range.best == TOWN_NO_WALL_X)
        return TOWN_NO_WALL_X;
    return scratch->x_range.base + scratch->x_range.best;
}

/* Returns the largest X where nearby map faces turned toward +X cover the given Y and Z, past the start of the
 * 64-unit cell of the query X and up to 20 past the query X itself, or 0 if there is none. */
s16 find_greatest_cell_intersection(s32 x, s32 y, s32 z) {
    s16 query_x = x;
    u16 query_y = y;
    u16 query_z = z;
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    s16 scan_y;
    s16 scan_x;
    s32 base_x = query_x & -TILE_SIZE;
    GameWork *game_work = &g_game_work;
    MapGrid *map;
    u16 *tiles;
    MapVertex *vertices;

    scan_x = query_x;
    scan_y = query_y;
    map = &game_work->map;

    scratch->x_range.bound = (query_x - base_x) + TOWN_WALL_MARGIN;
    scratch->x_range.best = 0;
    scratch->x_range.base = base_x;
    query_y &= TILE_SIZE - 1;
    scratch->y = query_y;
    scratch->z = query_z;
    scratch->planes = map->surface_planes;
    query_x &= TILE_SIZE - 1;
    scratch->x = query_x;
    scratch->base_y = query_y;
    tiles = map->cells;
    vertices = map->vertices;

    if (query_x >= TILE_SIZE / 2) {
        scratch->scan.x_step = TILE_SIZE;
    } else {
        scratch->scan.x_step = -TILE_SIZE;
    }

    if (scratch->y >= TILE_SIZE / 2) {
        scratch->scan.y_step = TILE_SIZE;
    } else {
        scratch->scan.y_step = -TILE_SIZE;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_x = scan_x;
    scratch->scan.start_y = scan_y;
    scratch->scan.outer_offset = 0;
    while (scratch->scan.outer_count < TOWN_CELLS_PER_AXIS) {
        scan_y = scratch->scan.start_y + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (scan_y >= town_map_row_extent) {
                break;
            }
        } else if (scan_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y = scratch->base_y - scratch->scan.outer_offset;
        while (scratch->scan.inner_count < TOWN_CELLS_PER_AXIS) {
            s16 tile_x;

            scan_x = scratch->scan.start_x + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0) {
                if (scan_x >= town_map_column_extent) {
                    break;
                }
            } else if (scan_x < 0) {
                break;
            }

            tile_x = map->maskX & (scan_x / TILE_SIZE);
            scratch->cell_index = tile_x;
            scratch->cell_index += (map->maskY & (scan_y / TILE_SIZE)) << map->shiftX;

            if (tiles[scratch->cell_index] != 0) {
                LitMeshFace *face;

                scratch->x_cell_offset = scratch->scan.inner_offset;
                face = map->cell_faces[tiles[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;; face++) {
                    if (scratch->planes[face->normal_uv2.halves.normal_index].vx > 0 &&
                        !(face->uv3_flags.parts.flags & LIT_FACE_BLEND)) {
                        s32 plane_x;

                        scratch->corners[0].vx = vertices[face->vertex_indices[2]].xy.parts.y - scratch->y;
                        scratch->corners[0].vy = vertices[face->vertex_indices[2]].z - scratch->z;
                        scratch->corners[1].vx = vertices[face->vertex_indices[3]].xy.parts.y - scratch->y;
                        scratch->corners[1].vy = vertices[face->vertex_indices[3]].z - scratch->z;
                        scratch->corners[2].vx = vertices[face->vertex_indices[1]].xy.parts.y - scratch->y;
                        scratch->corners[2].vy = vertices[face->vertex_indices[1]].z - scratch->z;
                        scratch->corners[3].vx = vertices[face->vertex_indices[0]].xy.parts.y - scratch->y;
                        scratch->corners[3].vy = vertices[face->vertex_indices[0]].z - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {

                            plane_x = (scratch->planes[face->normal_uv2.halves.normal_index].vy *
                                           (vertices[face->vertex_indices[0]].xy.parts.y - scratch->y) +
                                       scratch->planes[face->normal_uv2.halves.normal_index].vz *
                                           (vertices[face->vertex_indices[0]].z - scratch->z) +
                                       scratch->planes[face->normal_uv2.halves.normal_index].vx *
                                           vertices[face->vertex_indices[0]].xy.parts.x) /
                                      scratch->planes[face->normal_uv2.halves.normal_index].vx;
                            scratch->x = plane_x;
                            scratch->x += scratch->x_cell_offset;
                            if (scratch->x_range.bound >= scratch->x &&
                                scratch->x_range.best < scratch->x) {
                                scratch->x_range.best = scratch->x;
                            }
                        }
                    }

                    if ((face->uv3_flags.halves.counts_flags & TOWN_FACE_END_MASK) == TOWN_FACE_END) {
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

/* Store the vector from the probe to this vertex in the XZ plane. */
#define SET_WALL_CORNER(s, n, vertex) { \
    (s)->corners[n].vx = (vertex).xy.parts.x - (s)->x; \
    (s)->corners[n].vy = (vertex).z - (s)->z; \
}

/* Return the smallest Y, from about 20 behind the query Y, where nearby map faces turned toward -Y cover the given X
 * and Z, or 0x7FFF. */
s16 find_smallest_surface_y_across_tiles(s32 world_x, s32 world_y, s32 z) {
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    u16 *grid;
    MapVertex *vertices;
    s16 scan_x;
    s16 scan_y;
    s32 base_y;
    GameWork *game_work;
    MapGrid *map;

    scan_x = world_x;
    scan_y = world_y;
    base_y = (s16)(world_y & -TILE_SIZE);
    scratch->y_range.best = TOWN_NO_WALL_Y;
    scratch->y_range.bound = ((s16)world_y - base_y) - TOWN_WALL_MARGIN;
    scratch->y_range.base = base_y;
    scratch->x = world_x & (TILE_SIZE - 1);
    scratch->z = z;
    scratch->y = world_y & (TILE_SIZE - 1);
    scratch->base_x = world_x & (TILE_SIZE - 1);
    game_work = &g_game_work;
    map = &game_work->map;
    scratch->planes = map->surface_planes;
    grid = map->cells;
    vertices = map->vertices;

    /* Visit the neighbour across the nearer edge of each tile axis. */
    if (scratch->x >= TILE_SIZE / 2) {
        scratch->scan.x_step = TILE_SIZE;
    } else {
        scratch->scan.x_step = -TILE_SIZE;
    }

    if (scratch->y >= TILE_SIZE / 2) {
        scratch->scan.y_step = TILE_SIZE;
    } else {
        scratch->scan.y_step = -TILE_SIZE;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_x = scan_x;
    scratch->scan.start_y = scan_y;
    scratch->scan.outer_offset = 0;

    /* Only the boundary in the direction of travel ends a scan. */
    while (scratch->scan.outer_count < TOWN_CELLS_PER_AXIS) {
        scan_y = scratch->scan.start_y + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (scan_y >= town_map_row_extent) {
                break;
            }
        } else if (scan_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y_cell_offset = scratch->scan.outer_offset;

        while (scratch->scan.inner_count < TOWN_CELLS_PER_AXIS) {
            scan_x = scratch->scan.start_x + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0) {
                if (scan_x >= town_map_column_extent) {
                    break;
                }
            } else if (scan_x < 0) {
                break;
            }

            scratch->cell_index = map->maskX & (scan_x / TILE_SIZE);
            scratch->cell_index += (s16)(map->maskY & (scan_y / TILE_SIZE)) << map->shiftX;

            if (grid[scratch->cell_index] != 0) {
                LitMeshFace *face;

                scratch->x = scratch->base_x - scratch->scan.inner_offset;
                face = map->cell_faces[grid[scratch->cell_index] & TOWN_CELL_MODEL_MASK];
                for (;; face++) {
                    if (scratch->planes[face->normal_uv2.halves.normal_index].vy < 0 &&
                        !(face->uv3_flags.parts.flags & LIT_FACE_BLEND)) {
                        SET_WALL_CORNER(scratch, 0, vertices[face->vertex_indices[2]]);
                        SET_WALL_CORNER(scratch, 1, vertices[face->vertex_indices[3]]);
                        SET_WALL_CORNER(scratch, 2, vertices[face->vertex_indices[1]]);
                        SET_WALL_CORNER(scratch, 3, vertices[face->vertex_indices[0]]);

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            s32 plane_y;

                            plane_y =
                                (scratch->planes[face->normal_uv2.halves.normal_index].vx *
                                     (vertices[face->vertex_indices[0]].xy.parts.x - scratch->x) +
                                 scratch->planes[face->normal_uv2.halves.normal_index].vz *
                                     (vertices[face->vertex_indices[0]].z - scratch->z) +
                                 scratch->planes[face->normal_uv2.halves.normal_index].vy *
                                     vertices[face->vertex_indices[0]].xy.parts.y) /
                                scratch->planes[face->normal_uv2.halves.normal_index].vy;
                            /* Keep the signed halfword wall Y before adding the row offset. */
                            scratch->y = plane_y;
                            scratch->y += scratch->y_cell_offset;
                            if (scratch->y >= scratch->y_range.bound &&
                                scratch->y < scratch->y_range.best) {
                                scratch->y_range.best = scratch->y;
                            }
                        }
                    }

                    if ((face->uv3_flags.halves.counts_flags & TOWN_FACE_END_MASK) == TOWN_FACE_END) {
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

    if (scratch->y_range.best != TOWN_NO_WALL_Y) {
        return scratch->y_range.base + scratch->y_range.best;
    }
    return TOWN_NO_WALL_Y;
}

#undef SET_WALL_CORNER

/* Returns the largest Y where nearby map faces turned toward +Y cover the given X and Z, past the start of the 64-unit
 * cell of the query Y and up to 20 past the query Y itself, or 0 if there is none. */
s16 find_greatest_surface_y_across_tiles(s32 world_x, s32 world_y, s32 world_z) {
    ScratchQuad *scratch = (ScratchQuad *)0x1F800000;
    s16 scan_x = world_x;
    s16 scan_y = world_y;
    s16 query_z = world_z;
    s32 y_base;
    s32 negative_tile_size;
    GameWork *game_work = &g_game_work;
    MapGrid *map = &game_work->map;
    u16 *tiles;
    MapVertex *vertices;

    negative_tile_size = -TILE_SIZE;
    y_base = (s32)((u32)(world_y & negative_tile_size) << 16) >> 16;
    scratch->y_range.bound = ((s16)world_y - y_base) + TOWN_WALL_MARGIN;
    scratch->y_range.best = 0;
    scratch->y_range.base = y_base;
    scratch->x = world_x & (TILE_SIZE - 1);
    scratch->z = query_z;
    scratch->planes = map->surface_planes;
    scratch->y = world_y & (TILE_SIZE - 1);
    scratch->base_x = world_x & (TILE_SIZE - 1);
    tiles = map->cells;
    vertices = map->vertices;

    if ((world_x & (TILE_SIZE - 1)) >= TILE_SIZE / 2) {
        scratch->scan.x_step = TILE_SIZE;
    } else {
        scratch->scan.x_step = negative_tile_size;
    }

    if (scratch->y < TILE_SIZE / 2) {
        scratch->scan.y_step = -TILE_SIZE;
    } else {
        scratch->scan.y_step = TILE_SIZE;
    }

    scratch->scan.outer_count = 0;
    scratch->scan.start_x = scan_x;
    scratch->scan.start_y = scan_y;
    scratch->scan.outer_offset = 0;

    while (scratch->scan.outer_count < TOWN_CELLS_PER_AXIS) {
        scan_y = scratch->scan.start_y + scratch->scan.outer_offset;
        if (scratch->scan.y_step >= 0) {
            if (scan_y >= town_map_row_extent) {
                break;
            }
        } else if (scan_y < 0) {
            break;
        }

        scratch->scan.inner_count = 0;
        scratch->scan.inner_offset = 0;
        scratch->y_cell_offset = scratch->scan.outer_offset;

        while (scratch->scan.inner_count < TOWN_CELLS_PER_AXIS) {
            s32 scan_world_x;
            s32 scan_world_y;

            scan_x = scratch->scan.start_x + scratch->scan.inner_offset;
            if (scratch->scan.x_step >= 0) {
                if (scan_x >= town_map_column_extent) {
                    break;
                }
            } else if (scan_x < 0) {
                break;
            }

            scan_world_x = scan_x;
            scratch->cell_index = map->maskX & (scan_world_x / TILE_SIZE);

            scan_world_y = scan_y;
            scratch->cell_index +=
                (s16)(map->maskY & (scan_world_y / TILE_SIZE)) << map->shiftX;

            if (tiles[scratch->cell_index] != 0) {
                u16 tile_entry;
                LitMeshFace *face;

                scratch->x =
                    scratch->base_x - scratch->scan.inner_offset;
                tile_entry = tiles[scratch->cell_index];
                face = map->cell_faces[tile_entry & TOWN_CELL_MODEL_MASK];

                for (;;) {
                    if (scratch->planes[face->normal_uv2.halves.normal_index].vy > 0 &&
                        !(face->uv3_flags.parts.flags & LIT_FACE_BLEND)) {
                        s32 plane_y;

                        scratch->corners[0].vx =
                            vertices[face->vertex_indices[0]].xy.parts.x - scratch->x;
                        scratch->corners[0].vy =
                            vertices[face->vertex_indices[0]].z - scratch->z;
                        scratch->corners[1].vx =
                            vertices[face->vertex_indices[1]].xy.parts.x - scratch->x;
                        scratch->corners[1].vy =
                            vertices[face->vertex_indices[1]].z - scratch->z;
                        scratch->corners[2].vx =
                            vertices[face->vertex_indices[3]].xy.parts.x - scratch->x;
                        scratch->corners[2].vy =
                            vertices[face->vertex_indices[3]].z - scratch->z;
                        scratch->corners[3].vx =
                            vertices[face->vertex_indices[2]].xy.parts.x - scratch->x;
                        scratch->corners[3].vy =
                            vertices[face->vertex_indices[2]].z - scratch->z;

                        if (check_scratch_quad_half_turn_gaps(scratch) != 0) {
                            s16 local_x = scratch->x;

                            plane_y =
                                (scratch->planes[face->normal_uv2.halves.normal_index].vx *
                                     (vertices[face->vertex_indices[0]].xy.parts.x - local_x) +
                                 scratch->planes[face->normal_uv2.halves.normal_index].vz *
                                     (vertices[face->vertex_indices[0]].z - scratch->z) +
                                 scratch->planes[face->normal_uv2.halves.normal_index].vy *
                                     vertices[face->vertex_indices[0]].xy.parts.y) /
                                scratch->planes[face->normal_uv2.halves.normal_index].vy;
                            scratch->y = plane_y;
                            scratch->y += scratch->y_cell_offset;
                            if (scratch->y_range.bound >= scratch->y &&
                                scratch->y_range.best < scratch->y) {
                                scratch->y_range.best = scratch->y;
                            }
                        }
                    }

                    if ((face->uv3_flags.halves.counts_flags & TOWN_FACE_END_MASK) == TOWN_FACE_END) {
                        break;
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

    if (scratch->y_range.best == 0) {
        return 0;
    }
    return scratch->y_range.base + scratch->y_range.best;
}
