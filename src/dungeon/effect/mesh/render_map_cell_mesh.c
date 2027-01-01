#include "common.h"
#include "shared/game_state.h"

#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "shared/gpu_packets.h"
#include "sdk/libgte.h"
#include "dungeon/level.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "engine/effect.h"
#include "engine/graphics.h"
#include "engine/graphics/lit_mesh.h"
#include "engine/graphics/map_scan_scratch.h"
#include "town/map/surface_queries.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"

#define MAP_NORMAL_XY_FRACTION_MASK 0xFFF0FFF
#define SCAN_EDGE_COUNT 4
#define MAP_VERTEX_X_MASK 0xFFFF
#define GPU_DRAW_MODE_PAGE_MASK 0x9FF

/* Render visible dungeon cells as lit, textured polygons in the ordering table. */
void draw_map_cell_mesh(void) {
    MapCellMeshScratch *scratch;
    MapCellMeshScratch *view_scratch;
    SVECTOR view_corners[VIEW_OUTLINE_POINTS];
    MapVertex *vertices;
    DungeonGenerationCell *cells;
    SVECTOR *normals;
    s32 ground_height;
    s32 edge_x;
    s32 overlay_color;
    s32 normal_index;
    u16 neighbor_flags;
    u16 corner_0_x;
    u16 corner_0_y;
    u16 corner_0_z;
    u16 corner_1_x;
    u16 corner_1_y;
    u16 corner_1_z;
    u16 corner_2_x;
    u16 corner_2_y;
    u16 corner_2_z;
    u16 corner_3_x;
    u16 corner_3_y;
    u16 corner_3_z;
    GameView *view;
    TerrainQuadPacket *packet;
    MapGrid *map;
    GameWork *scene;
    LitMeshFace *face;
    s32 edge_index;
    s32 view_height;
    s32 vertex_x;

    scene = &g_game_work;
    view_scratch = (MapCellMeshScratch *)0x1F800000;
    view = &scene->view;
    map = &scene->map;
    cells = map->cells;
    vertices = map->vertices;
    normals = map->surface_planes;
    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        GpuContext *context;
        s32 width_shift;
        s32 height_shift;
        s32 max_column;
        s32 max_row;
        s32 flat_color;
        u32 draw_mode;
        u32 blend_enabled;
        GpuContext *render_buffer;

        ground_height = sample_terrain_surface_height(view->camera_position.vx,
                                                      view->camera_position.vy,
                                                      view->camera_position.vz - HEIGHT_STEP);

        if (ground_height <= TERRAIN_NO_FLOOR) {
            view_scratch->view_height = ground_height;
        } else {
            view_scratch->view_height = 0;
        }
        SetColorMatrix(&view->color_matrix);
        SetFogFar(view->fog_far, view->projection_distance);
        SetLightMatrix(&view->light_matrix);
        scratch = view_scratch;
        view_height = scratch->view_height;
        scene->view.clip_height = 442;
        build_screen_outline(view, view_corners, view_height);
        if (view_outline_snap_pending != 0) {
            corner_0_x = view_corners[0].vx;
            corner_0_y = view_corners[0].vy;
            corner_0_z = view_corners[0].vz;
            corner_1_x = view->outline[1].vx;
            corner_1_y = view->outline[1].vy;
            corner_1_z = view->outline[1].vz;
            corner_2_x = view->outline[2].vx;
            corner_2_y = view->outline[2].vy;
            corner_2_z = view->outline[2].vz;
            corner_3_x = view->outline[3].vx;
            corner_3_y = view->outline[3].vy;
            corner_3_z = view->outline[3].vz;
            view_outline_snap_pending = 0;
            view->outline[0].vx = corner_0_x;
            view->outline[4].vx = corner_0_x;
            view->outline[0].vy = corner_0_y;
            view->outline[0].vz = corner_0_z;
            view->outline[4].vz = corner_0_z;
            view->outline[1].vx = corner_1_x;
            view->outline[1].vy = corner_1_y;
            view->outline[1].vz = corner_1_z;
            view->outline[2].vx = corner_2_x;
            view->outline[2].vy = corner_2_y;
            view->outline[2].vz = corner_2_z;
            view->outline[3].vx = corner_3_x;
            view->outline[3].vy = corner_3_y;
            view->outline[3].vz = corner_3_z;
        } else {
            view->outline[0].vx += (view_corners[0].vx - view->outline[0].vx) >> 1;
            view->outline[0].vy += (view_corners[0].vy - view->outline[0].vy) >> 1;
            view->outline[0].vz += (view_corners[0].vz - view->outline[0].vz) >> 1;
            view->outline[1].vx += (view_corners[1].vx - view->outline[1].vx) >> 1;
            view->outline[1].vy += (view_corners[1].vy - view->outline[1].vy) >> 1;
            view->outline[1].vz += (view_corners[1].vz - view->outline[1].vz) >> 1;
            view->outline[2].vx += (view_corners[2].vx - view->outline[2].vx) >> 1;
            view->outline[2].vy += (view_corners[2].vy - view->outline[2].vy) >> 1;
            view->outline[2].vz += (view_corners[2].vz - view->outline[2].vz) >> 1;
            view->outline[3].vx += (view_corners[3].vx - view->outline[3].vx) >> 1;
            view->outline[3].vy += (view_corners[3].vy - view->outline[3].vy) >> 1;
            view->outline[3].vz += (view_corners[3].vz - view->outline[3].vz) >> 1;
            view->outline[4].vx = view->outline[0].vx;
            view->outline[4].vy = view->outline[0].vy;
            view->outline[4].vz = view->outline[0].vz;
        }

        scratch->scan.color = view->tint.word;
        context = scene->draw_buffer;
        width_shift = map->shiftX;
        height_shift = map->shiftY;
        max_column = map->maskX;
        max_row = map->maskY;

        flat_color = GAME_STATE->options.option_color;
        draw_mode = GAME_STATE->options.draw_mode;
        blend_enabled = GAME_STATE->options.blend_enabled;
        scratch->scan.x_shift = width_shift;
        scratch->blend = blend_enabled;
        scratch->scan.ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE + 2];
        scratch->scan.y_shift = height_shift;
        scratch->scan.map_width = TILE_SIZE << scratch->scan.x_shift;
        scratch->scan.column_mask = max_column;
        scratch->scan.row_mask = max_row;
        scratch->scan.flat_color = flat_color;
        scratch->draw_mode = draw_mode;
        render_buffer = scene->draw_buffer;
        scratch->scan.map_height = TILE_SIZE << scratch->scan.y_shift;
        packet = render_buffer->packetCursor;
        /* The map may fill the first 65 per cent of the packet storage. */
        scratch->packet_end = &render_buffer->packets[sizeof(render_buffer->packets) * 65 / 100];
        scratch->scan.last_normal = 0xFFFF;
        scratch->active_edges = SCAN_EDGE_COUNT;
        scratch->scan.scan_y = init_polygon_edges(view->outline, scratch->scan.edges, &scratch->active_edges);
        if (scratch->active_edges != 0) {
            do {
                for (edge_index = SCAN_EDGE_COUNT - 1; edge_index >= 0; edge_index--) {
                    if (scratch->scan.edges[edge_index].state == SCAN_EDGE_WAITING) {
                        if (scratch->scan.edges[edge_index].start_y <= scratch->scan.scan_y) {
                            scratch->scan.edges[edge_index].state = SCAN_EDGE_ACTIVE;
                        }
                    }
                }
                scratch->scan.min_x.word = 0x7FFF;
                scratch->scan.max_x = -0x7FFF;
                for (edge_index = SCAN_EDGE_COUNT - 1; edge_index >= 0; edge_index--) {
                    if (scratch->scan.edges[edge_index].state > SCAN_EDGE_WAITING) {
                        edge_x = scratch->scan.edges[edge_index].x;
                        scratch->scan.edge_x = edge_x;
                        if (edge_x < scratch->scan.min_x.word) {
                            scratch->scan.min_x.word = edge_x;
                        } else {
                            if (scratch->scan.max_x < edge_x) {
                                scratch->scan.max_x = edge_x;
                            }
                        }

                        scratch->scan.edges[edge_index].error += scratch->scan.edges[edge_index].error_inc;
                        while (scratch->scan.edges[edge_index].error >= 0) {
                            scratch->scan.edges[edge_index].x += scratch->scan.edges[edge_index].x_inc;
                            scratch->scan.edges[edge_index].error -= scratch->scan.edges[edge_index].error_dec;
                            scratch->scan.edges[edge_index].remaining_x -= TILE_SIZE;
                            if (scratch->scan.edges[edge_index].remaining_x <= 0) {
                                break;
                            }
                        }
                        scratch->scan.edge_x = scratch->scan.edges[edge_index].x;
                        if (scratch->scan.edge_x < scratch->scan.min_x.word) {
                            scratch->scan.min_x.word = scratch->scan.edge_x;
                        }
                        if (scratch->scan.edge_x > scratch->scan.max_x) {
                            scratch->scan.max_x = scratch->scan.edge_x;
                        }
                    }
                }
                if (scratch->scan.scan_y >= 0 && scratch->scan.scan_y <= scratch->scan.map_height) {
                    scratch->scan.min_x.word = (scratch->scan.min_x.word - TILE_SIZE / 2) & -TILE_SIZE;
                    if (scratch->scan.min_x.word < 0) {
                        scratch->scan.min_x.word = 0;
                    }
                    scratch->scan.max_x = (scratch->scan.max_x + TILE_SIZE / 2) & -TILE_SIZE;
                    if (scratch->scan.max_x > scratch->scan.map_width) {
                        scratch->scan.max_x = scratch->scan.map_width;
                    }
                    scratch->scan.row_base = (((u32)scratch->scan.scan_y >> TILE_SHIFT) & scratch->scan.row_mask)
                                             << scratch->scan.x_shift;
                    scratch->scan.column = ((u32)scratch->scan.min_x.word >> TILE_SHIFT) & scratch->scan.column_mask;
                    while (scratch->scan.max_x >= scratch->scan.min_x.word) {
                        scratch->scan.cell_index = scratch->scan.row_base + scratch->scan.column;
                        if (cells[scratch->scan.cell_index].kind != CELL_KIND_EMPTY) {
                            s32 vertex_value;
                            s32 vertex_offset;
                            MapVertex *vertex;
                            s32 vertex_xy;

                            scratch->scan.cell_height = cells[scratch->scan.cell_index].height;
                            face = map->cell_faces[cells[scratch->scan.cell_index].kind];
                            for (;;) {
                                vertex_xy = scratch->scan.min_x.parts.x;
                                scratch->face_attr.word = face->normal_uv2.word;
                                vertex_value = face->vertex_indices[0];
                                vertex_offset = face->uv3_flags.word;
                                scratch->face_control.word = vertex_offset;
                                vertex_value = vertices[vertex_value].xy.word;
                                /* BYTES: the height word is read back as a halfword at each vertex; a plain read differs. */
                                vertex_offset = (u16)scratch->scan.cell_height;
                                scratch->vtx.word = vertex_value;
                                vertex_value = face->vertex_indices[0];
                                vertex_x = scratch->vtx.parts.x;
                                /* BYTES: Using &vertices[index] for Z compiles to other code. */
                                vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
                                vertex_xy += vertex_x;
                                vertex_value = (u16)vertex->z;
                                vertex_xy &= MAP_VERTEX_X_MASK;
                                vertex_value -= vertex_offset;
                                scratch->scan.v[0].z = vertex_value;
                                vertex_value = scratch->vtx.parts.y;
                                vertex_offset = scratch->scan.scan_y;
                                vertex_value = (s16)vertex_value;
                                vertex_offset += vertex_value;
                                vertex_offset <<= 16;
                                vertex_value = face->vertex_indices[1];
                                vertex_xy |= vertex_offset;
                                scratch->scan.v[0].xy = vertex_xy;

                                vertex_xy = scratch->scan.min_x.parts.x;
                                vertex_offset = (u16)scratch->scan.cell_height;
                                scratch->vtx.word = vertices[vertex_value].xy.word;
                                vertex_value = face->vertex_indices[1];
                                vertex_x = scratch->vtx.parts.x;
                                /* BYTES: Using &vertices[index] for Z compiles to other code. */
                                vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
                                vertex_xy += vertex_x;
                                vertex_value = (u16)vertex->z;
                                vertex_xy &= MAP_VERTEX_X_MASK;
                                vertex_value -= vertex_offset;
                                scratch->scan.v[1].z = vertex_value;
                                vertex_value = scratch->vtx.parts.y;
                                vertex_offset = scratch->scan.scan_y;
                                vertex_value = (s16)vertex_value;
                                vertex_offset += vertex_value;
                                vertex_offset <<= 16;
                                vertex_value = face->vertex_indices[2];
                                vertex_xy |= vertex_offset;
                                scratch->scan.v[1].xy = vertex_xy;

                                vertex_xy = scratch->scan.min_x.parts.x;
                                scratch->vtx.word = vertices[vertex_value].xy.word;
                                vertex_offset = scratch->vtx.parts.y;
                                vertex_xy += scratch->vtx.parts.x;
                                vertex_xy &= MAP_VERTEX_X_MASK;
                                vertex_offset = (s16)vertex_offset;
                                vertex_value = (scratch->scan.scan_y + vertex_offset) << 16;
                                vertex_xy |= vertex_value;
                                scratch->scan.v[2].xy = vertex_xy;
                                scratch->scan.v[2].z = vertices[face->vertex_indices[2]].z - scratch->scan.cell_height;
                                gte_ldv3(&scratch->scan.v[0], &scratch->scan.v[1], &scratch->scan.v[2]);

                                scratch->scan.v[3].z = vertices[face->vertex_indices[3]].z - scratch->scan.cell_height;
                                gte_rtpt_b();
                                gte_nclip();
                                gte_stopz(&scratch->scan.clip_area);
                                if (scratch->scan.clip_area >= 0) {
                                    gte_stflg(&scratch->scan.flag);
                                    if (scratch->scan.flag == 0) {
                                        gte_stsxy3_g3(packet);
                                        gte_avsz3();
                                        gte_stotz(&scratch->scan.depth);
                                        normal_index = scratch->face_attr.parts.x;
                                        if (scratch->scan.last_normal != normal_index) {
                                            scratch->scan.last_normal = normal_index;
                                            if (normals[normal_index].vz >= 0) {
                                                /* The face looks straight along an axis: x and y are each 0 or a whole unit. */
                                                /* BYTES: x and y of the normal are tested as one word; two member tests load two halfwords. */
                                                if (!(*(s32 *)&normals[normal_index].vx &
                                                      MAP_NORMAL_XY_FRACTION_MASK)) {
                                                    /* BYTES: x and y are copied as one word; two member stores copy two halfwords. */
                                                    *(s32 *)&scratch->scan.step = *(s32 *)&normals[normal_index].vx;
                                                    if (scratch->scan.step.x > 0) {
                                                        scratch->scan.step.x = 1;
                                                    } else if (scratch->scan.step.x < 0) {
                                                        scratch->scan.step.x = -1;
                                                    }
                                                    if (scratch->scan.step.y > 0) {
                                                        scratch->scan.step.y = 1 << scratch->scan.x_shift;
                                                    } else if (scratch->scan.step.y < 0) {
                                                        scratch->scan.step.y = -(1 << scratch->scan.x_shift);
                                                    }

                                                    scratch->scan.neighbor_index =
                                                        (scratch->scan.column + scratch->scan.step.x) &
                                                        scratch->scan.column_mask;
                                                    scratch->scan.neighbor_index +=
                                                        (scratch->scan.row_base + scratch->scan.step.y) &
                                                        (scratch->scan.row_mask << scratch->scan.x_shift);
                                                    neighbor_flags = cells[scratch->scan.neighbor_index].flags;
                                                    if (neighbor_flags & TILE_SHOWS_NEIGHBOR_SIDES) {
                                                        scratch->scan.min_height = 0x7FFF;
                                                    } else if (neighbor_flags & TILE_SEE_THROUGH) {
                                                        if (cells[scratch->scan.cell_index].flags & TILE_SEE_THROUGH) {
                                                            if (!(scratch->face_control.parts.flags &
                                                                  LIT_FACE_KEEP_WHEN_SEE_THROUGH)) {
                                                                if (scratch->face_control.parts.group_counts !=
                                                                        LIT_FACE_LAST_WITHOUT_SKIP ||
                                                                    scratch->face_control.parts.flags >= 0) {
                                                                    face++;
                                                                    scratch->scan.last_normal = 0xFFFF;
                                                                    continue;
                                                                }
                                                                break;
                                                            }
                                                            scratch->scan.min_height = 0x7FFF;
                                                        } else {
                                                            scratch->scan.min_height = 0x7FFF;
                                                        }
                                                    } else if (neighbor_flags & TILE_CHECK_HEIGHT) {
                                                        scratch->scan.min_height = 0x7FFF;
                                                    } else {
                                                        scratch->scan.min_height =
                                                            -cells[scratch->scan.neighbor_index].height;
                                                    }
                                                } else {
                                                    scratch->scan.min_height = 0x7FFF;
                                                }
                                            } else {
                                                scratch->scan.min_height = 0x7FFF;
                                            }
                                            gte_ldrgb(&scratch->scan.color);
                                            gte_ldv0(&normals[scratch->scan.last_normal]);
                                            gte_nccs();
                                            gte_strgb(&scratch->scan.lit_color);
                                        }
                                        if (((s16)scratch->scan.v[0].z >= scratch->scan.min_height) &&
                                            ((s16)scratch->scan.v[1].z >= scratch->scan.min_height) &&
                                            ((s16)scratch->scan.v[2].z >= scratch->scan.min_height) &&
                                            ((s16)scratch->scan.v[3].z >= scratch->scan.min_height)) {
                                            if (scratch->face_control.parts.flags >= 0) {
                                                face += scratch->face_control.parts.group_counts & LIT_GROUP_COUNT_MASK;
                                                continue;
                                            }
                                        } else {
                                            scratch->vtx.word =
                                                vertices[face->vertex_indices[3]].xy.word;
                                            scratch->scan.v[3].xy =
                                                ((scratch->scan.min_x.parts.x + scratch->vtx.parts.x) &
                                                 MAP_VERTEX_X_MASK) |
                                                ((scratch->scan.scan_y + (s16)scratch->vtx.parts.y) << 16);
                                            gte_ldv0(&scratch->scan.v[3]);
                                            packet->uv0.word = face->uv_clut;
                                            gte_rtps_b();
                                            packet->uv1.word = face->uv_page;
                                            packet->uv2.halves.uv = scratch->face_attr.parts.y;
                                            packet->uv3.halves.uv = scratch->face_control.parts.uv3;
                                            gte_stsxy(&packet->xy3.word);
                                            gte_stszotz(&scratch->scan.fourth_depth);

                                            scratch->scan.depth = (scratch->scan.depth + scratch->scan.depth * 2 +
                                                                   scratch->scan.fourth_depth) >>
                                                                  2;
                                            if ((u32)scratch->scan.depth < 446) {
                                                packet->tag.len = GPU_POLY_FT4_LENGTH;
                                                packet->color.word = scratch->scan.lit_color;
                                                if (scratch->face_control.parts.flags & LIT_FACE_BLEND) {
                                                    packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
                                                } else {
                                                    if ((scratch->blend != 0) &&
                                                        (cells[scratch->scan.cell_index].flags & TILE_SEE_THROUGH) &&
                                                        !(scratch->face_control.parts.flags &
                                                          LIT_FACE_KEEP_WHEN_SEE_THROUGH) &&
                                                        (((s16)scratch->scan.v[0].z < scratch->view_height) ||
                                                         ((s16)scratch->scan.v[1].z < scratch->view_height) ||
                                                         ((s16)scratch->scan.v[2].z < scratch->view_height) ||
                                                         ((s16)scratch->scan.v[3].z < scratch->view_height))) {
                                                        packet->uv0.word =
                                                            packet->xy1.word;
                                                        packet->xy1.word =
                                                            packet->xy2.word;
                                                        packet->uv1.word =
                                                            packet->xy3.word;
                                                        overlay_color = scratch->scan.flat_color;
                                                        packet->tag.len = GPU_POLY_F4_LENGTH;
                                                        packet->color.word = overlay_color;
                                                        addPrim(&scratch->scan.ordering_table[scratch->scan.depth],
                                                                packet);
                                                        packet++;
                                                        packet->tag.len = GPU_DRAW_TPAGE_LENGTH;

                                                        packet->color.word =
                                                            0xE1000000 | (scratch->draw_mode & GPU_DRAW_MODE_PAGE_MASK);
                                                    }
                                                }
                                                addPrim(&scratch->scan.ordering_table[scratch->scan.depth], packet);
                                                packet++;
                                            } else if ((u32)scratch->scan.depth < 478) {
                                                packet->tag.len = GPU_POLY_FT4_LENGTH;
                                                packet->color.word = scratch->scan.lit_color;
                                                packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
                                                addPrim(&scratch->scan.ordering_table[scratch->scan.depth], packet);
                                                packet++;
                                            } else {
                                                break;
                                            }
                                            if ((scratch->face_control.parts.group_counts & LIT_GROUP_COUNT_MASK) ==
                                                LIT_FACE_GROUP_LAST) {
                                                if (scratch->face_control.parts.flags >= 0) {
                                                    face += (scratch->face_control.parts.group_counts >>
                                                             LIT_FACES_BEHIND_SHIFT) +
                                                            1;
                                                    continue;
                                                }
                                            } else {
                                                face++;
                                                continue;
                                            }
                                        }
                                    }
                                } else {
                                    if (normals[scratch->face_attr.parts.x].vz < 0) {
                                        if ((scratch->face_control.halves.counts_flags & TOWN_FACE_END_MASK) !=
                                            TOWN_FACE_END) {
                                            face++;
                                            continue;
                                        }
                                    } else {
                                        if ((scratch->face_control.parts.group_counts & LIT_FACES_BEHIND_MASK) ||
                                            scratch->face_control.parts.flags >= 0) {
                                            face += scratch->face_control.parts.group_counts & LIT_GROUP_COUNT_MASK;
                                            continue;
                                        }
                                    }
                                }
                                break;
                            }

                            if (scratch->packet_end < (u8 *)packet) {
                                scene->draw_buffer->packetCursor = packet;
                                return;
                            }
                        }
                        scratch->scan.column++;
                        scratch->scan.column &= scratch->scan.column_mask;
                        scratch->scan.min_x.word += TILE_SIZE;
                    }
                }
                scratch->scan.scan_y += TILE_SIZE;
                for (edge_index = SCAN_EDGE_COUNT - 1; edge_index >= 0; edge_index--) {
                    if (scratch->scan.edges[edge_index].state > SCAN_EDGE_WAITING) {
                        scratch->scan.edges[edge_index].remaining_y -= TILE_SIZE;
                        if (scratch->scan.edges[edge_index].remaining_y < -127) {
                            scratch->scan.edges[edge_index].state = SCAN_EDGE_INACTIVE;
                            scratch->active_edges--;
                        }
                    }
                }
            } while (scratch->active_edges != 0);
        }
        scene->draw_buffer->packetCursor = packet;
    }
}
