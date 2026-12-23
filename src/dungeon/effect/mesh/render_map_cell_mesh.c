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
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"


/* One face of a cell's face list (0x18 bytes): four vertex indices, the packet's UV/CLUT and UV/tpage words, then the
 * attribute word (normal index in the low half) and the info word (texture, skip count, flags). */
typedef struct CellFace {
    u16 v0;             /* 0x00 */
    u16 v1;             /* 0x02 */
    u16 v2;             /* 0x04 */
    u16 v3;             /* 0x06 */
    s32 uv0_clut;       /* 0x08 */
    s32 uv1_tpage;      /* 0x0C */
    s32 attr;           /* 0x10 */
    s32 info;           /* 0x14 */
} CellFace;

/* A map normal (8 bytes): packed x/y word and height sign. */
typedef struct MapNormal {
    s32 xy;
    s16 z;
    s16 pad_06;
} MapNormal;

typedef struct {
    s32 color;                  /* 0x000 */
    s32 lit_color;              /* 0x004 */
    s32 cur_x;                  /* 0x008 */
    s32 cur_y;                  /* 0x00C */
    ScratchPair step;           /* 0x010 */
    ScratchPair min_x;          /* 0x014 */
    s32 max_x;                  /* 0x018 */
    ScanEdge edges[4];          /* 0x01C */
    u32 *ordering_table;        /* 0x0BC */
    u8 pad_0C0[0x8];
    s32 otz;                    /* 0x0C8 */
    u8 pad_0CC[0x8];
    s32 otz4;                   /* 0x0D4 */
    s32 flag;                   /* 0x0D8 */
    s32 opz;                    /* 0x0DC */
    MapCellVertex v[4];         /* 0x0E0 */
    u8 pad_100[0x10];
    s32 overlay_color;          /* 0x110 */
    s32 map_width;              /* 0x114 */
    s32 map_height;             /* 0x118 */
    s32 column_mask;            /* 0x11C */
    s32 row_mask;               /* 0x120 */
    s32 width_shift;            /* 0x124 */
    s32 height_shift;           /* 0x128 */
    s32 cell_height;             /* 0x12C */
    u8 pad_130[0x4];
    s32 column;                 /* 0x134 */
    s32 row_base;               /* 0x138 */
    s32 neighbor_index;         /* 0x13C */
    u8 pad_140[0x4];
    s32 cell_index;             /* 0x144 */
    s32 min_height;             /* 0x148 */
    s32 last_normal;            /* 0x14C */
    u8 pad_150[0x8];
    s32 view_height;            /* 0x158 */
    u8 pad_15C[0x8];
    ScratchPair vtx;            /* 0x164 */
    u8 pad_168[0x4];
    u16 face_uv3;               /* 0x16C */
    u8 face_skip;
    u8 face_flags;
    ScratchPair face_attr;      /* 0x170: normal index and packed UV2 */
    u16 active_edges;           /* 0x174 */
    u16 draw_mode;              /* 0x176 */
    u16 blend;                  /* 0x178 */
    u16 pad_17A;
    u8 *packet_end;             /* 0x17C */
} MapCellMeshScratch;

#define MAP_CELL_MESH_SCRATCH ((MapCellMeshScratch *)0x1F800000)


/* Render visible dungeon cells as lit, textured polygons in the ordering table. */
void render_map_cell_mesh(void) {
    MapCellMeshScratch *scratch;
    MapCellMeshScratch *view_scratch;
    SVECTOR view_corners[6];
    MapVertex *vertices;
    DungeonGenerationCell *cells;
    MapNormal *normals;
    s32 face_skip;
    s32 coord;
    s32 view_height;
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
    s32 face_flags;
    GameView *view;
    TerrainQuadPacket *packet;
    MapGrid *map;
    GameWork *scene;
    CellFace *face;
    s32 loop_tmp;
    s32 view_depth;
    s32 vertex_x;

    scene = &g_game_work;
    view_scratch = MAP_CELL_MESH_SCRATCH;
    view = &scene->view;
    map = &scene->map;
    cells = map->cells;
    vertices = map->vertices;
    normals = map->surface_planes;
    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        ScanEdge *edges;
        u32 *ordering_table;
        GpuContext *context;
        s32 width_shift;
        s32 height_shift;
        s32 max_column;
        s32 max_row;
        s32 flat_color;
        u32 draw_mode;
        u32 draw_flags;
        s32 map_height;
        void *render_buffer;

        coord = sample_terrain_surface_height(view->camera_position.camera_position_x,
            view->camera_position.camera_position_y,
            view->camera_position.camera_position_z - 0x20);

        if (coord <= TERRAIN_NO_FLOOR) {
            view_scratch->view_height = coord;
        } else {
            view_scratch->view_height = 0;
        }
        SetColorMatrix(&view->color_matrix);
        SetFogFar(view->fog_far, view->projection_distance);
        SetLightMatrix(&view->light_matrix);
        scratch = view_scratch;
        view_depth = scratch->view_height;
        scene->view.clip_height = 0x1BA;
        build_screen_outline(view, view_corners, view_depth);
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

        scratch->color = view->tint.word;
        context = scene->draw_buffer;
        width_shift = map->shiftX;
        height_shift = map->shiftY;
        max_column = map->maskX;
        max_row = map->maskY;

        flat_color = GAME_STATE->options.option_color;
        draw_mode = GAME_STATE->options.draw_mode;
        draw_flags = GAME_STATE->options.blend_enabled;
        scratch->width_shift = width_shift;
        scratch->blend = draw_flags;
        scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE + 2];
        scratch->height_shift = height_shift;
        scratch->map_width = 0x40 << scratch->width_shift;
        scratch->column_mask = max_column;
        scratch->row_mask = max_row;
        scratch->overlay_color = flat_color;
        scratch->draw_mode = draw_mode;
        /* one local holds the context, then a packet limit 0xAF3A bytes into it (inside the packet storage) */
        render_buffer = scene->draw_buffer;
        scratch->map_height = 0x40 << scratch->height_shift;
        context = render_buffer;
        packet = context->packetCursor;
        render_buffer = (u8 *)render_buffer + 0xAF3A;
        scratch->last_normal = 0xFFFF;
        scratch->packet_end = render_buffer;
        scratch->active_edges = 4;
        scratch->cur_y = init_polygon_edges(view->outline, scratch->edges, &scratch->active_edges);
        if (scratch->active_edges != 0) {
            do {
                for (loop_tmp = 3; loop_tmp >= 0; loop_tmp--) {
                    if (scratch->edges[loop_tmp].state == 0) {
                        if (scratch->edges[loop_tmp].start_y <= scratch->cur_y) {
                            scratch->edges[loop_tmp].state = 1;
                        }
                    }
                }
                scratch->min_x.word = 0x7FFF;
                scratch->max_x = -0x7FFF;
                for (loop_tmp = 3; loop_tmp >= 0; loop_tmp--) {
                    if (scratch->edges[loop_tmp].state > 0) {
                        coord = scratch->edges[loop_tmp].x;
                        scratch->cur_x = coord;
                        if (coord < scratch->min_x.word) {
                            scratch->min_x.word = coord;
                        } else {
                            if (scratch->max_x < coord) {
                                scratch->max_x = coord;
                            }
                        }

                        scratch->edges[loop_tmp].error += scratch->edges[loop_tmp].error_inc;
                        while (scratch->edges[loop_tmp].error >= 0) {
                            scratch->edges[loop_tmp].x += scratch->edges[loop_tmp].x_inc;
                            scratch->edges[loop_tmp].error -= scratch->edges[loop_tmp].error_dec;
                            scratch->edges[loop_tmp].height -= 0x40;
                            if (scratch->edges[loop_tmp].height <= 0) {
                                break;
                            }
                        }
                        scratch->cur_x = scratch->edges[loop_tmp].x;
                        if (scratch->cur_x < scratch->min_x.word) {
                            scratch->min_x.word = scratch->cur_x;
                        }
                        if (scratch->cur_x > scratch->max_x) {
                            scratch->max_x = scratch->cur_x;
                        }
                    }
                }
                if (scratch->cur_y >= 0 && scratch->cur_y <= scratch->map_height) {
                    scratch->min_x.word = (scratch->min_x.word - 0x20) & ~0x3F;
                    if (scratch->min_x.word < 0) {
                        scratch->min_x.word = 0;
                    }
                    scratch->max_x = (scratch->max_x + 0x20) & ~0x3F;
                    if (scratch->max_x > scratch->map_width) {
                        scratch->max_x = scratch->map_width;
                    }
                    scratch->row_base = (((u32) scratch->cur_y >> 6) & scratch->row_mask)
                        << scratch->width_shift;
                    scratch->column = ((u32) scratch->min_x.word >> 6) & scratch->column_mask;
                    while (scratch->max_x >= scratch->min_x.word) {
                        scratch->cell_index = scratch->row_base + scratch->column;
                        if (cells[scratch->cell_index].kind != 0) {
                            s32 vertex_value;
                            s32 vertex_offset;
                            MapVertex *vertex;
                            s32 vertex_xy;

                            scratch->cell_height = cells[scratch->cell_index].value;
                            face = map->cell_faces[cells[scratch->cell_index].kind];
                            for (;;) {
                                vertex_xy = scratch->min_x.parts.x;
                                scratch->face_attr.word = face->attr;
                                vertex_value = face->v0;
                                vertex_offset = face->info;
                                /* BYTES: Splitting the UV, count and flags changes the face transfer. */
                                *(s32 *)&scratch->face_uv3 = vertex_offset;
                                vertex_value = vertices[vertex_value].xy;
                                /* BYTES: the height word is read back as a halfword at each vertex; a plain read differs. */
                                vertex_offset = (u16)scratch->cell_height;
                                scratch->vtx.word = vertex_value;
                                vertex_value = face->v0;
                                vertex_x = scratch->vtx.parts.x;
                                vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
                                vertex_xy += vertex_x;
                                vertex_value = vertex->z;
                                vertex_xy &= 0xFFFF;
                                vertex_value -= vertex_offset;
                                scratch->v[0].z = vertex_value;
                                vertex_value = scratch->vtx.parts.y;
                                vertex_offset = scratch->cur_y;
                                vertex_value = (s16)vertex_value;
                                vertex_offset += vertex_value;
                                vertex_offset <<= 16;
                                vertex_value = face->v1;
                                vertex_xy |= vertex_offset;
                                scratch->v[0].xy = vertex_xy;

                                vertex_xy = scratch->min_x.parts.x;
                                vertex_offset = (u16)scratch->cell_height;
                                scratch->vtx.word = vertices[vertex_value].xy;
                                vertex_value = face->v1;
                                vertex_x = scratch->vtx.parts.x;
                                vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
                                vertex_xy += vertex_x;
                                vertex_value = vertex->z;
                                vertex_xy &= 0xFFFF;
                                vertex_value -= vertex_offset;
                                scratch->v[1].z = vertex_value;
                                vertex_value = scratch->vtx.parts.y;
                                vertex_offset = scratch->cur_y;
                                vertex_value = (s16)vertex_value;
                                vertex_offset += vertex_value;
                                vertex_offset <<= 16;
                                vertex_value = face->v2;
                                vertex_xy |= vertex_offset;
                                scratch->v[1].xy = vertex_xy;

                                vertex_xy = scratch->min_x.parts.x;
                                scratch->vtx.word = vertices[vertex_value].xy;
                                vertex_offset = scratch->vtx.parts.y;
                                vertex_xy += scratch->vtx.parts.x;
                                vertex_xy &= 0xFFFF;
                                vertex_offset = (s16)vertex_offset;
                                vertex_value = (scratch->cur_y + vertex_offset) << 16;
                                vertex_xy |= vertex_value;
                                scratch->v[2].xy = vertex_xy;
                                scratch->v[2].z = vertices[face->v2].z - scratch->cell_height;
                                gte_ldv3(&scratch->v[0], &scratch->v[1], &scratch->v[2]);

                                scratch->v[3].z = vertices[face->v3].z - scratch->cell_height;
                                gte_rtpt_b();
                                gte_nclip();
                                gte_stopz(&scratch->opz);
                                if (scratch->opz >= 0) {
                                    gte_stflg(&scratch->flag);
                                    if (scratch->flag == 0) {
                                        gte_stsxy3_g3(packet);
                                        gte_avsz3();
                                        gte_stotz(&scratch->otz);
                                        normal_index = scratch->face_attr.parts.x;
                                        if (scratch->last_normal != normal_index) {
                                            scratch->last_normal = normal_index;
                                            if (normals[normal_index].z >= 0) {
                                                if (!(normals[normal_index].xy & 0x0FFF0FFF)) {
                                                    scratch->step.word = normals[normal_index].xy;
                                                    if ((s16)scratch->step.parts.x > 0) {
                                                        scratch->step.parts.x = 1;
                                                    } else if ((s16)scratch->step.parts.x < 0) {
                                                        *(s16 *)&scratch->step.parts.x = -1;
                                                    }
                                                    if ((s16)scratch->step.parts.y > 0) {
                                                        scratch->step.parts.y = 1 << scratch->width_shift;
                                                    } else if ((s16)scratch->step.parts.y < 0) {
                                                        scratch->step.parts.y = -(1 << scratch->width_shift);
                                                    }

                                                    scratch->neighbor_index = (scratch->column + (s16)scratch->step.parts.x) & scratch->column_mask;
                                                    scratch->neighbor_index += (scratch->row_base + (s16)scratch->step.parts.y) & (scratch->row_mask << scratch->width_shift);
                                                    neighbor_flags = cells[scratch->neighbor_index].flags;
                                                    if (neighbor_flags & 1) {
                                                        scratch->min_height = 0x7FFF;
                                                    } else if (neighbor_flags & 0x80) {
                                                        if (cells[scratch->cell_index].flags & 0x80) {
                                                            if (!(scratch->face_flags & 2)) {
                                                                if (scratch->face_skip != 1 || (s8)scratch->face_flags >= 0) {
                                                                    face++;
                                                                    scratch->last_normal = 0xFFFF;
                                                                    continue;
                                                                }
                                                                break;
                                                            }
                                                            scratch->min_height = 0x7FFF;
                                                        } else {
                                                            scratch->min_height = 0x7FFF;
                                                        }
                                                    } else if (neighbor_flags & TILE_CHECK_HEIGHT) {
                                                        scratch->min_height = 0x7FFF;
                                                    } else {
                                                        scratch->min_height = -cells[scratch->neighbor_index].value;
                                                    }
                                                } else {
                                                    scratch->min_height = 0x7FFF;
                                                }
                                            } else {
                                                scratch->min_height = 0x7FFF;
                                            }
                                            gte_ldrgb(&scratch->color);
                                            gte_ldv0(&normals[scratch->last_normal]);
                                            gte_nccs();
                                            gte_strgb(&scratch->lit_color);
                                        }
                                        if (((s16) scratch->v[0].z >= scratch->min_height)
                                            && ((s16) scratch->v[1].z >= scratch->min_height)
                                            && ((s16) scratch->v[2].z >= scratch->min_height)
                                            && ((s16) scratch->v[3].z >= scratch->min_height)) {
                                            if ((s8) scratch->face_flags >= 0) {
                                                face += scratch->face_skip & 0xF;
                                                continue;
                                            }
                                        } else {
                                            scratch->vtx.word =
                                                vertices[face->v3].xy;
                                            scratch->v[3].xy = ((scratch->min_x.parts.x + scratch->vtx.parts.x) & 0xFFFF)
                                                | ((scratch->cur_y + (s16) scratch->vtx.parts.y) << 0x10);
                                            gte_ldv0(&scratch->v[3]);
                                            packet->uv0.w = face->uv0_clut;
                                            gte_rtps_b();
                                            packet->uv1.w = face->uv1_tpage;
                                            packet->uv2.h.uv = scratch->face_attr.parts.y;
                                            packet->uv3.h.uv = scratch->face_uv3;
                                            gte_stsxy(&packet->xy3.word);
                                            gte_stszotz(&scratch->otz4);

                                            scratch->otz = (scratch->otz + scratch->otz * 2 + scratch->otz4) >> 2;
                                            if ((u32)scratch->otz < 0x1BE) {
                                                packet->tag.link.len = 9;
                                                packet->color.word = scratch->lit_color;
                                                if (scratch->face_flags & 1) {
                                                    packet->color.c.code |= 2;
                                                } else {
                                                    if ((scratch->blend != 0)
                                                        && (cells[scratch->cell_index].flags & 0x80)
                                                        && !(scratch->face_flags & 2)
                                                        && (((s16) scratch->v[0].z < scratch->view_height)
                                                        || ((s16) scratch->v[1].z < scratch->view_height)
                                                        || ((s16) scratch->v[2].z < scratch->view_height)
                                                        || ((s16) scratch->v[3].z < scratch->view_height))) {
                                                        packet->uv0.w =
                                                            packet->xy1.word;
                                                        packet->xy1.word =
                                                            packet->xy2.word;
                                                        packet->uv1.w =
                                                            packet->xy3.word;
                                                        overlay_color = scratch->overlay_color;
                                                        packet->tag.link.len = 5;
                                                        packet->color.word = overlay_color;
                                                        addPrim(&scratch->ordering_table[scratch->otz], packet);
                                                        packet++;
                                                        packet->tag.link.len = 1;

                                                        packet->color.word = 0xE1000000 | (scratch->draw_mode & 0x9FF);
                                                    }
                                                }
                                                addPrim(&scratch->ordering_table[scratch->otz], packet);
                                                packet++;
                                            } else if ((u32)scratch->otz < 0x1DE) {
                                                packet->tag.link.len = 9;
                                                packet->color.word = scratch->lit_color;
                                                packet->color.c.code |= 2;
                                                addPrim(&scratch->ordering_table[scratch->otz], packet);
                                                packet++;
                                            } else {
                                                break;
                                            }
                                            if ((scratch->face_skip & 0xF) == 1) {
                                                if ((s8) scratch->face_flags >= 0) {
                                                    face += (scratch->face_skip >> 4) + 1;
                                                    continue;
                                                }
                                            } else {
                                                face++;
                                                continue;
                                            }
                                        }
                                    }
                                } else {
                                    if (normals[scratch->face_attr.parts.x].z < 0) {
                                        if ((*(u16 *)&scratch->face_skip & 0x80FF) != 0x8001) {
                                            face++;
                                            continue;
                                        }
                                    } else {
                                        if ((scratch->face_skip & 0xF0) || (s8) scratch->face_flags >= 0) {
                                            face += scratch->face_skip & 0xF;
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
                        scratch->column++;
                        scratch->column &= scratch->column_mask;
                        scratch->min_x.word += 0x40;
                    }
                }
                scratch->cur_y += 0x40;
                for (loop_tmp = 3; loop_tmp >= 0; loop_tmp--) {
                    if (scratch->edges[loop_tmp].state > 0) {
                        scratch->edges[loop_tmp].remaining -= 0x40;
                        if (scratch->edges[loop_tmp].remaining < -0x7F) {
                            scratch->edges[loop_tmp].state = -1;
                            scratch->active_edges--;
                        }
                    }
                }
            } while (scratch->active_edges != 0);
        }
        scene->draw_buffer->packetCursor = packet;
    }
}
