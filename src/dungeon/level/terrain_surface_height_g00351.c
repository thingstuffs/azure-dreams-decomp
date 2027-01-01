/* Terrain surface height. */
#include "dungeon/level/sample_terrain_surface_height.h"
#include "dungeon/level.h"
#include "engine/graphics/lit_mesh.h"
#include "sdk/libgte.h"
#include "dungeon/level/generation_cell.h"

/* Finds the highest floor at (x, y) that does not lie above min_height, or returns 0x400. Z grows downward. */
s16 sample_terrain_surface_height(u16 x, u16 y, s16 min_height) {
    TerrainQueryScratch *terrain_scratch = (TerrainQueryScratch *)0x1F800000;
    MapGrid *tables;
    DungeonGenerationCell *cells;
    MapVertex *vertices;
    SVECTOR *normals;
    s32 cell_x;
    s32 cell_y;
    LitMeshFace *primitive;

    terrain_scratch->query.query_x = x & (TILE_SIZE - 1);
    cell_x = x >> TILE_SHIFT;
    terrain_scratch->query.query_y = y & (TILE_SIZE - 1);
    terrain_scratch->query.limit = min_height;
    terrain_scratch->query.cell_index = cell_x;
    tables = &g_game_work.map;
    vertices = tables->vertices;
    cells = tables->cells;
    normals = tables->surface_planes;
    if (cell_x < 0) {
        terrain_scratch->query.cell_index = 0;
    } else if (cell_x >= GENERATION_GRID_SIDE) {
        terrain_scratch->query.cell_index = 63;
    }
    cell_y = y >> TILE_SHIFT;
    terrain_scratch->query.best_height = cell_y;
    if (cell_y < 0) {
        terrain_scratch->query.best_height = 0;
    } else if (cell_y >= GENERATION_GRID_SIDE) {
        terrain_scratch->query.best_height = 63;
    }
    terrain_scratch->query.cell_index += terrain_scratch->query.best_height << tables->shiftX;
    terrain_scratch->query.best_height = TERRAIN_NO_SURFACE;

    if (cells[terrain_scratch->query.cell_index].kind != CELL_KIND_EMPTY) {
        terrain_scratch->query.face_offset = -cells[terrain_scratch->query.cell_index].height;
        primitive = tables->cell_faces[cells[terrain_scratch->query.cell_index].kind];
        while (normals[primitive->normal_uv2.halves.normal_index].vz < -TERRAIN_FLOOR_NORMAL_Z_LIMIT) {
            u8 group_counts;

            if (!(primitive->uv3_flags.parts.flags & LIT_FACE_BLEND)) {
                u16 local_x;
                u16 local_y;
                u16 vertex_index;
                u16 p3_x;
                u16 p3_y;

                vertex_index = primitive->vertex_indices[0];
                local_x = terrain_scratch->query.query_x;
                local_y = terrain_scratch->query.query_y;
                terrain_scratch->corners[0].packed_xy = vertices[vertex_index].xy.word;
                terrain_scratch->corners[0].half.x -= local_x;
                terrain_scratch->corners[0].half.y -= local_y;
                terrain_scratch->corners[1].packed_xy = vertices[primitive->vertex_indices[1]].xy.word;
                terrain_scratch->corners[1].half.x -= local_x;
                terrain_scratch->corners[1].half.y -= local_y;
                terrain_scratch->corners[2].packed_xy = vertices[primitive->vertex_indices[3]].xy.word;
                terrain_scratch->corners[2].half.x -= local_x;
                terrain_scratch->corners[2].half.y -= local_y;
                terrain_scratch->corners[3].packed_xy = vertices[primitive->vertex_indices[2]].xy.word;
                p3_x = terrain_scratch->corners[3].half.x - local_x;
                p3_y = terrain_scratch->corners[3].half.y - local_y;
                terrain_scratch->corners[3].half.x = p3_x;
                terrain_scratch->corners[3].half.y = p3_y;
                if (is_point_in_quad(terrain_scratch) != 0) {
                    s32 height =
                        (normals[primitive->normal_uv2.halves.normal_index].vx *
                             (vertices[primitive->vertex_indices[0]].xy.parts.x - (s16)terrain_scratch->query.query_x) +
                         normals[primitive->normal_uv2.halves.normal_index].vy *
                             (vertices[primitive->vertex_indices[0]].xy.parts.y - terrain_scratch->query.query_y) +
                         normals[primitive->normal_uv2.halves.normal_index].vz *
                             vertices[primitive->vertex_indices[0]].z) /
                        normals[primitive->normal_uv2.halves.normal_index].vz;
                    s16 raw_offset;
                    s32 height_limit;
                    s32 cell_height;

                    terrain_scratch->query.candidate_height = height;
                    raw_offset = terrain_scratch->query.face_offset;
                    height_limit = terrain_scratch->query.limit;
                    cell_height = height + raw_offset;
                    terrain_scratch->query.candidate_height = cell_height;
                    if (cell_height >= height_limit) {
                        if (cell_height < terrain_scratch->query.best_height) {
                            terrain_scratch->query.best_height = cell_height;
                        }
                    }
                }
            }
            group_counts = primitive->uv3_flags.parts.group_counts;
            if ((group_counts & LIT_GROUP_COUNT_MASK) == LIT_FACE_GROUP_LAST) {
                if (primitive->uv3_flags.parts.flags < 0) {
                    break;
                }
                if (group_counts & LIT_FACES_BEHIND_MASK) {
                    primitive += (group_counts >> LIT_FACES_BEHIND_SHIFT) + 1;
                    continue;
                }
            }
            primitive++;
        }
    }

    return terrain_scratch->query.best_height;
}

/* True if the query point is inside the quad: seen from it, no step from one corner to the next turns more than half
 * a turn. */
s32 is_point_in_quad(TerrainQueryScratch *poly) {
    s32 delta_3;
    s32 p3_angle;
    s32 delta_1;
    s32 p2_angle;
    s32 delta_2;
    s32 p1_angle;
    s32 turn_1;
    s32 turn_2;
    s32 turn_3;

    if (poly->corners[0].packed_xy == 0) {
        return 1;
    }
    if (poly->corners[3].packed_xy == 0) {
        return 1;
    }
    poly->turn.angles[0] = ratan2(poly->corners[0].half.y, poly->corners[0].half.x);
    p3_angle = ratan2(poly->corners[3].half.y, poly->corners[3].half.x);
    poly->turn.angles[3] = p3_angle;
    delta_1 = p3_angle - poly->turn.angles[0];
    turn_1 = (ANGLE_FULL_TURN - delta_1) & ANGLE_MASK;
    poly->turn.gaps[2] = turn_1;
    poly->turn.angles[3] = delta_1;
    if (turn_1 > ANGLE_HALF_TURN) {
        return 0;
    }
    if (poly->corners[2].packed_xy == 0) {
        return 1;
    }
    p2_angle = ratan2(poly->corners[2].half.y, poly->corners[2].half.x);
    poly->turn.angles[2] = p2_angle;
    delta_2 = p2_angle - poly->turn.angles[0];
    turn_2 = (poly->turn.angles[3] - delta_2) & ANGLE_MASK;
    poly->turn.gaps[1] = turn_2;
    poly->turn.angles[2] = delta_2;
    if (turn_2 > ANGLE_HALF_TURN) {
        return 0;
    }
    if (poly->corners[1].packed_xy == 0) {
        return 1;
    }
    p1_angle = ratan2(poly->corners[1].half.y, poly->corners[1].half.x);
    poly->turn.angles[1] = p1_angle;
    delta_3 = (p1_angle - poly->turn.angles[0]) & ANGLE_MASK;
    poly->turn.angles[1] = delta_3;
    if (delta_3 > ANGLE_HALF_TURN) {
        return 0;
    }
    turn_3 = (poly->turn.angles[2] - delta_3) & ANGLE_MASK;
    poly->turn.gaps[0] = turn_3;
    return turn_3 <= ANGLE_HALF_TURN;
}
