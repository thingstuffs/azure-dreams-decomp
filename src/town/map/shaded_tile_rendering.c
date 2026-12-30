#include "slus/map_state.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
/* Shaded tile rendering. */
#include "town/map/shaded_tile_rendering.h"
#include "town/map/wide_culling_data.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/lit_mesh.h"
#include "town/map.h"
#include "engine/graphics.h"
#include "dungeon/level/movement_limits.h"
#include "shared/runtime_dispatch.h"

/* Set texture coordinates, page, and palette for a 32-by-32 quad. */
void set_texture_quad_32_uv(u16 texture_page, u16 palette, u8 texture_u, u8 texture_v) {
    MapTileTextureCoords *uv = &map_tile_uvs;
    u8 right_u;
    u8 bottom_v;

    uv->uv0_clut.bytes.u = uv->uv2.bytes.u = texture_u;
    right_u = texture_u + 0x1F;
    uv->uv0_clut.bytes.v = uv->uv1_tpage.bytes.v = texture_v;
    bottom_v = texture_v + 0x1F;
    uv->uv1_tpage.bytes.u = uv->uv3.bytes.u = right_u;
    uv->uv2.bytes.v = uv->uv3.bytes.v = bottom_v;
    uv->uv1_tpage.halves.attr = texture_page;
    uv->uv0_clut.halves.attr = palette;
}

enum TownTileScan {
    TOWN_CLIP_TOP = -136,
    TOWN_WIDE_CLIP_TOP = -184,
    TOWN_CLIP_BOTTOM = 290,
    TOWN_OUTLINE_EDGES = 4,
    TOWN_EDGES_OFFSET = 0x1C,
    TOWN_EDGE_COUNT_OFFSET = 0x174,
    TOWN_EDGE_WAITING = 0,
    TOWN_EDGE_ACTIVE = 1,
    TOWN_EDGE_DONE = -1,
    TOWN_X_EXTREME_SENTINEL = 0x7FFF,
    TOWN_REPEAT_MASK = 3
};

enum TownTileFace {
    TOWN_INITIAL_NORMAL = 0xFFFF,
    TOWN_NORMAL_XY_FRACTIONS = 0x0FFF0FFF,
    TOWN_TILE_DEPTHS = 512,
    TOWN_FAR_FACE_DEPTH = 449,
    TOWN_BACKING_DEPTH_BIAS = 4
};

/* Among the maps of SCENE_PLACE these skip the empty-cell pass. The reason is unknown. */
enum TownEmptyCellExclusions {
    TOWN_NO_FILL_FIRST = 0x25,
    TOWN_NO_FILL_LAST = 0x29,
    TOWN_NO_FILL_SINGLE = 0x34
};

#define TOWN_FADE_FLAGS (TOWN_CELL_SEE_THROUGH | TOWN_CELL_CAN_FADE)
#define TOWN_DRAW_MODE_COMMAND 0xE1000000
#define TOWN_DRAW_MODE_MASK 0x9FF

/* The face flags are signed, but their scratch copy is unsigned. Test bit 7 in that copy. */
static __inline__ s32 tile_face_sign(u32 flags) {
    return flags << 24;
}

/* Widen the view upward, leaving the lower edge fixed. */
static __inline__ SVECTOR *build_tile_outline(GameWork *work) {
    SVECTOR *outline;

    if (map_wide_culling[0] != 0) {
        work->view.clip_y = TOWN_WIDE_CLIP_TOP;
        work->view.clip_height = TOWN_CLIP_BOTTOM - TOWN_WIDE_CLIP_TOP;
    } else {
        work->view.clip_y = TOWN_CLIP_TOP;
        work->view.clip_height = TOWN_CLIP_BOTTOM - TOWN_CLIP_TOP;
    }
    outline = work->view.outline;
    build_screen_outline(&work->view, outline, 0);
    return outline;
}

/* The scan counts both waiting and active edges. Only positive states contribute to a row. */
static __inline__ void start_tile_edge(MapScanScratch *scan, s32 i, s32 active) {
    if (scan->edges[i].state == TOWN_EDGE_WAITING && scan->edges[i].start_y <= scan->scan_y) {
        scan->edges[i].state = active;
    }
}

static __inline__ void include_edge_x(MapScanScratch *scan, s32 x) {
    scan->edge_x = x;
    if (scan->edge_x < scan->min_x.word) {
        scan->min_x.word = scan->edge_x;
    }
    if (scan->edge_x > scan->max_x) {
        scan->max_x = scan->edge_x;
    }
}

/* A shallow edge can cross several columns in one row. Either end can widen the span. */
static __inline__ void include_tile_edge_step(MapScanScratch *scan, s32 i) {
    include_edge_x(scan, scan->edges[i].x);
    scan->edges[i].error += scan->edges[i].error_inc;
    if (scan->edges[i].error >= 0) {
        do {
            scan->edges[i].x += scan->edges[i].x_inc;
            scan->edges[i].remaining_x -= TILE_SIZE;
            scan->edges[i].error -= scan->edges[i].error_dec;
        } while (scan->edges[i].remaining_x > 0 && scan->edges[i].error >= 0);
    }
    include_edge_x(scan, scan->edges[i].x);
}

static __inline__ void start_tile_row(MapScanScratch *scan) {
    /* Expand by half a tile before snapping both ends to the grid. */
    scan->min_x.word = (scan->min_x.word - TILE_SIZE / 2) & ~(TILE_SIZE - 1);
    scan->max_x = (scan->max_x + TILE_SIZE / 2) & ~(TILE_SIZE - 1);

    /* Clamp the source row while keeping the world Y for projection. */
    scan->column = scan->min_x.word / TILE_SIZE;
    scan->row_base = scan->scan_y / TILE_SIZE;
    if (scan->row_base < 0) {
        scan->row_base = 0;
    } else if (scan->row_base >= scan->row_mask) {
        scan->row_base = scan->row_mask << scan->x_shift;
    } else {
        scan->row_base <<= scan->x_shift;
    }
}

/* Beyond each side of the map, repeat that side's four columns. */
static __inline__ void find_tile_model(MapScanScratch *scan, const u16 *cells) {
    if (scan->column < 0) {
        scan->cell_index = scan->row_base + (scan->column & TOWN_REPEAT_MASK);
    } else if (scan->column >= scan->column_mask) {
        scan->cell_index = scan->row_base + scan->column_mask
                         + (scan->column & TOWN_REPEAT_MASK) - TOWN_REPEAT_MASK;
    } else {
        scan->cell_index = scan->row_base + scan->column;
    }
    scan->tile_index = cells[scan->cell_index] & TOWN_CELL_MODEL_MASK;
}

static __inline__ void retire_tile_edge(ShadedTileScratch *scratch, s32 i) {
    if (scratch->scan.edges[i].state > TOWN_EDGE_WAITING) {
        scratch->scan.edges[i].remaining -= TILE_SIZE;
        if (scratch->scan.edges[i].remaining <= 0) {
            scratch->scan.edges[i].state = TOWN_EDGE_DONE;
            scratch->edge_count--;
        }
    }
}

/* Count the three-corner average three times. Round up with the fourth depth, then bias and clamp. */
static __inline__ void set_tile_depth(MapScanScratch *scan, s32 bias) {
    scan->depth = ((scan->depth + scan->depth * 2 + scan->fourth_depth + 3) >> 2) + bias;
    if ((u32)scan->depth >= TOWN_TILE_DEPTHS) {
        scan->depth = TOWN_TILE_DEPTHS - 1;
    }
}

/* Even a flat quad or a one-word draw command occupies a full textured slot. */
static __inline__ LitMeshQuadPacket *queue_tile_packet(MapScanScratch *scan, LitMeshQuadPacket *packet) {
    addPrim(scan->ordering_table + scan->depth, packet);
    return packet + 1;
}

/* Project a dark tile at ground level. Bias its depth toward the back of the ordering table. */
static __inline__ void project_tile_backing(MapScanScratch *scan, LitMeshQuadPacket *packet,
                                           s32 *first_xy, const MapTileTextureCoords *uvs) {
    scan->v[0].z = scan->v[1].z = scan->v[2].z = scan->v[3].z = 0;
    scan->v[0].xy = scan->min_x.parts.x | (scan->scan_y << 16);
    scan->v[1].xy = (u16)(scan->min_x.parts.x + TILE_SIZE) | (scan->scan_y << 16);
    scan->v[2].xy = scan->min_x.parts.x | ((scan->scan_y + TILE_SIZE) << 16);
    scan->v[3].xy = (u16)(scan->min_x.parts.x + TILE_SIZE) | ((scan->scan_y + TILE_SIZE) << 16);

    gte_ldv3(first_xy, &scan->v[1], &scan->v[2]);
    packet->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL >> 1);
    gte_rtpt_b();
    gte_avsz3();
    gte_stotz(&scan->depth);
    gte_stsxy3_g3(packet);

    gte_ldv0(&scan->v[3]);
    packet->uv_clut.word = map_tile_uvs.uv0_clut.word;
    gte_rtps_b();
    gte_stsxy(&packet->xy3);
    packet->uv_page.word = uvs->uv1_tpage.word;
    packet->uv2 = uvs->uv2.uv;
    packet->uv3 = uvs->uv3.uv;
    gte_stszotz(&scan->fourth_depth);
    set_tile_depth(scan, TOWN_BACKING_DEPTH_BIAS);
    setlen(packet, GPU_POLY_FT4_LENGTH);
}

/* The two halves wrap independently. A carry from X must not change Y. */
static __inline__ u32 translate_corner_xy(MapScanScratch *scan, u32 x, s32 offset_x, s32 offset_y) {
    s32 y;

    x += offset_x;
    x &= 0xFFFF;
    offset_y <<= 16;
    y = scan->scan_y;
    offset_y >>= 16;
    return x | ((y + offset_y) << 16);
}

static __inline__ void store_tile_triangle(ShadedTileScratch *scratch, const LitMeshFace *face,
                                           const MapVertex *vertices) {
    const MapVertex *vertex;
    s32 vertex_offset;
    s32 vertex_value;
    u16 offset_y;
    s32 y_shift;
    u32 vertex_xy;
    u32 offset_x;

    /* Save the normal index with UV2, and the traversal bytes with UV3. */
    vertex_value = face->normal_uv2.word;
    vertex_xy = scratch->scan.min_x.parts.x;
    scratch->face_attr.word = vertex_value;
    vertex_value = face->vertex_indices[0];
    vertex_offset = face->uv3_flags.word;
    *(s32 *)&scratch->face_uv3 = vertex_offset;

    /* Reload the index for Z after staging the XY word in scratch. */
    vertex_value = vertices[vertex_value].xy.word;
    vertex_offset = (u16)scratch->scan.cell_height;
    scratch->vtx.word = vertex_value;
    vertex_value = face->vertex_indices[0];
    offset_x = scratch->vtx.parts.x;
    /* BYTES: Using &vertices[index] for Z compiles to other code. */
    vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
    vertex_xy += offset_x;
    vertex_value = (u16)vertex->z;

    /* Store corners 0 and 1 in Z, XY order. Read the next index while packing the current Y.
     * vertex_value holds Z on entry and the next index on exit. */
    vertex_xy &= 0xFFFF;
    vertex_value -= vertex_offset;
    scratch->scan.v[0].z = vertex_value;
    vertex_value = scratch->vtx.parts.y;
    vertex_offset = scratch->scan.scan_y;
    y_shift = vertex_value << 16;
    vertex_value = face->vertex_indices[1];
    y_shift >>= 16;
    vertex_offset += y_shift;
    vertex_offset <<= 16;
    vertex_xy |= vertex_offset;
    scratch->scan.v[0].xy = vertex_xy;

    vertex_xy = scratch->scan.min_x.parts.x;
    vertex_offset = (u16)scratch->scan.cell_height;
    vertex_value = vertices[vertex_value].xy.word;
    scratch->vtx.word = vertex_value;
    vertex_value = face->vertex_indices[1];
    offset_x = scratch->vtx.parts.x;
    /* BYTES: Using &vertices[index] for Z compiles to other code. */
    vertex = (MapVertex *)(vertex_value * sizeof(MapVertex) + (s32)vertices);
    vertex_xy += offset_x;
    vertex_value = (u16)vertex->z;

    vertex_xy &= 0xFFFF;
    vertex_value -= vertex_offset;
    scratch->scan.v[1].z = vertex_value;
    vertex_value = scratch->vtx.parts.y;
    vertex_offset = scratch->scan.scan_y;
    y_shift = vertex_value << 16;
    vertex_value = face->vertex_indices[2];
    y_shift >>= 16;
    vertex_offset += y_shift;
    vertex_offset <<= 16;
    vertex_xy |= vertex_offset;
    scratch->scan.v[1].xy = vertex_xy;

    /* Corner 2 completes the triangle. Defer corner 3 until the winding test passes. */
    vertex_xy = scratch->scan.min_x.parts.x;
    vertex_value = vertices[vertex_value].xy.word;
    scratch->vtx.word = vertex_value;
    vertex_value = scratch->vtx.parts.x;
    /* BYTES: Plain Y reads here and at corner 3 compile to other code. */
    offset_y = ((volatile ShadedTileScratch *)scratch)->vtx.parts.y;
    scratch->scan.v[2].xy = translate_corner_xy(&scratch->scan, vertex_xy, vertex_value, offset_y);
    scratch->scan.v[2].z = vertices[face->vertex_indices[2]].z - scratch->scan.cell_height;
}

/* Translate three corners to world coordinates and leave their projected winding in clip_area. */
static __inline__ void project_tile_triangle(ShadedTileScratch *scratch, const LitMeshFace *face,
                                            const MapVertex *vertices, s32 *first_xy) {
    store_tile_triangle(scratch, face, vertices);

    gte_ldv3(first_xy, &scratch->scan.v[1], &scratch->scan.v[2]);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&scratch->scan.clip_area);
}

/* Faces with the same normal can reuse the last lit color, even across cells. */
static __inline__ void light_tile_face(MapScanScratch *scan, const SVECTOR *normals, s32 normal_index) {
    if (scan->last_normal != normal_index) {
        scan->last_normal = normal_index;
        gte_ldrgb(&scan->color);
        gte_ldv0(&normals[scan->last_normal]);
        gte_nccs();
        gte_strgb(&scan->lit_color);
    }
}

/* Once the winding passes, finish the quad and update its lighting, UVs and depth. */
static __inline__ void finish_tile_projection(ShadedTileScratch *scratch, const LitMeshFace *face,
                                              const MapVertex *vertices, const SVECTOR *normals,
                                              LitMeshQuadPacket *packet) {
    s32 vertex_index;
    u32 tile_x;
    s32 offset_x;
    u16 offset_y;

    scratch->scan.v[3].z = vertices[face->vertex_indices[3]].z - scratch->scan.cell_height;
    gte_stsxy3_g3(packet);
    gte_avsz3();
    gte_stotz(&scratch->scan.depth);
    light_tile_face(&scratch->scan, normals, scratch->face_attr.parts.x);

    vertex_index = face->vertex_indices[3];
    tile_x = scratch->scan.min_x.parts.x;
    scratch->vtx.word = vertices[vertex_index].xy.word;
    offset_x = scratch->vtx.parts.x;
    offset_y = ((volatile ShadedTileScratch *)scratch)->vtx.parts.y;
    scratch->scan.v[3].xy = translate_corner_xy(&scratch->scan, tile_x, offset_x, offset_y);

    /* Store the CLUT word before the projection of the fourth corner starts, and the other texture words while it runs. */
    gte_ldv0(&scratch->scan.v[3]);
    packet->uv_clut.word = face->uv_clut;
    gte_rtps_b();
    packet->uv_page.word = face->uv_page;
    packet->uv2 = scratch->face_attr.parts.y;
    packet->uv3 = scratch->face_uv3;
    gte_stsxy(&packet->xy3);
    gte_stszotz(&scratch->scan.fourth_depth);
    set_tile_depth(&scratch->scan, 0);
}

/* Publish the cursor before the optional empty-cell pass takes over the scratchpad. */
static __inline__ void finish_town_tiles(GameWork *work, LitMeshQuadPacket *packet, ShadedTileScratch *scratch) {
    MapRuntimeState *scene;

    work->draw_buffer->packetCursor = packet;
    scene = &map_runtime_state;
    if (scene->scene_selector == SCENE_PLACE &&
        (scene->map_index < TOWN_NO_FILL_FIRST || scene->map_index > TOWN_NO_FILL_LAST) &&
        scene->map_index != TOWN_NO_FILL_SINGLE) {
        draw_empty_map_cell_quads(scratch->packet_limit);
    }
}

/* Scan the camera footprint one tile row at a time and queue the visible faces of each model. */
void render_shaded_map_tiles(void) {
    MapVertex *vertices;
    SVECTOR *normals;
    u16 *tile_map;
    LitMeshQuadPacket *packet;
    MapGrid *map_data;
    ScratchAddress scratch;
    GameWork *render_state;

    render_state = &g_game_work;
    map_data = &render_state->map;
    tile_map = map_data->cells;
    vertices = map_data->vertices;
    normals = map_data->surface_planes;

    /* Load the lighting and fog, build the ground-plane outline and set up the scan. */
    {
        GameView *view;
        SVECTOR *outline;
        ScanEdge *edges;
        u16 *edge_count;
        s32 tint;
        GpuContext *buffer;

        SetColorMatrix(&render_state->view.color_matrix);
        view = &render_state->view;
        SetFogFar(view->fog_far, view->projection_distance);
        scratch = (ScratchAddress) { (ShadedTileScratch *)0x1F800000 };
        SetLightMatrix(&render_state->view.light_matrix);
        outline = build_tile_outline(render_state);

        /* BYTES: Direct member addresses compile to other code. */
        edges = (ScanEdge *)(scratch.address | TOWN_EDGES_OFFSET);
        tint = render_state->view.tint.word;
        edge_count = (u16 *)(scratch.address | TOWN_EDGE_COUNT_OFFSET);
        scratch.ptr->scan.color = tint;

        /* Snapshot the grid bounds and drawing options before updating the scan. */
        {
            u32 *ordering_table = &render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
            s32 width_shift = map_data->shiftX;
            s32 height_shift = map_data->shiftY;
            s32 max_column = map_data->maskX;
            s32 max_row = map_data->maskY;
            GameState *game = GAME_STATE;
            s32 flat_color = game->options.option_color;
            u8 draw_mode = game->options.draw_mode;
            u32 blend_enabled = game->options.blend_enabled;

            scratch.ptr->scan.x_shift = width_shift;
            scratch.ptr->blend_enabled = blend_enabled;
            scratch.ptr->scan.ordering_table = ordering_table;
            scratch.ptr->scan.y_shift = height_shift;
            scratch.ptr->scan.map_width = TILE_SIZE << scratch.ptr->scan.x_shift;
            scratch.ptr->scan.column_mask = max_column;
            scratch.ptr->scan.row_mask = max_row;
            scratch.ptr->scan.flat_color = flat_color;
            scratch.ptr->draw_mode = draw_mode;
        }

        buffer = render_state->draw_buffer;
        scratch.ptr->scan.map_height = TILE_SIZE << scratch.ptr->scan.y_shift;

        packet = buffer->packetCursor;
        scratch.ptr->scan.last_normal = TOWN_INITIAL_NORMAL;
        scratch.ptr->edge_count = TOWN_OUTLINE_EDGES;
        /* The map may use 80 percent of the packet storage from this cursor. */
        scratch.ptr->packet_limit = (u8 *)packet + sizeof(buffer->packets) * 80 / 100;
        scratch.ptr->scan.scan_y = init_polygon_edges(outline, edges, edge_count);
    }

    if (scratch.ptr->edge_count != 0) {
        s32 edge_index;

        /* BYTES: Naming the active state, draw-mode length and group count separately moves this load. */
        s32 one = 1;
        s32 *first_xy = &scratch.ptr->scan.v[0].xy;
        const MapTileTextureCoords *backing_uvs = &map_tile_uvs;

        do {
            /* Collect the edges that have reached their first row. */
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                start_tile_edge(&scratch.ptr->scan, edge_index, one);
            }

            /* The span covers both ends of every active edge step. */
            scratch.ptr->scan.min_x.word = TOWN_X_EXTREME_SENTINEL;
            scratch.ptr->scan.max_x = -TOWN_X_EXTREME_SENTINEL;
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                if (scratch.ptr->scan.edges[edge_index].state > TOWN_EDGE_WAITING) {
                    include_tile_edge_step(&scratch.ptr->scan, edge_index);
                }
            }
            start_tile_row(&scratch.ptr->scan);

            while (scratch.ptr->scan.min_x.word <= scratch.ptr->scan.max_x) {
                find_tile_model(&scratch.ptr->scan, tile_map);
                if (scratch.ptr->scan.tile_index != 0) {
                    LitMeshFace *polygon;

                    /* Either flag adds a backing tile. Both together can replace a face with a flat quad. */
                    scratch.ptr->tile_flags = tile_map[scratch.ptr->scan.cell_index] & TOWN_FADE_FLAGS;
                    if (scratch.ptr->tile_flags != 0) {
                        project_tile_backing(&scratch.ptr->scan, packet, first_xy, backing_uvs);
                        packet = queue_tile_packet(&scratch.ptr->scan, packet);
                    }

                    /* Place each model at the cell origin with no height adjustment. */
                    scratch.ptr->scan.cell_height = 0;
                    polygon = map_data->cell_faces[scratch.ptr->scan.tile_index];
                    for (;;) {
                        if (polygon->uv_page != 0) {
                            s32 group_counts;

                            project_tile_triangle(scratch.ptr, polygon, vertices, first_xy);
                            if (scratch.ptr->scan.clip_area >= 0) {
                                finish_tile_projection(scratch.ptr, polygon, vertices, normals, packet);

                                /* At long range, negative Z at corner 0 ends the model unless the face
                                 * is level and points up. The test checks for negative normal Z and
                                 * zero fractional bits in X and Y. */
                                /* BYTES: Separate X and Y tests load two halfwords instead of one word. */
                                if ((scratch.ptr->scan.depth >= TOWN_FAR_FACE_DEPTH
                                     && (scratch.ptr->scan.v[0].z << 16) < 0
                                     && (normals[scratch.ptr->scan.last_normal].vz >= 0
                                         || (*(s32 *)&normals[scratch.ptr->scan.last_normal].vx & TOWN_NORMAL_XY_FRACTIONS)))
                                    || (u32)scratch.ptr->scan.depth >= TOWN_TILE_DEPTHS) {
                                    break;
                                }

                                /* A face's own blend flag takes priority over the cell fade. */
                                setlen(packet, GPU_POLY_FT4_LENGTH);
                                packet->color.word = scratch.ptr->scan.lit_color;
                                if (scratch.ptr->face_flags & LIT_FACE_BLEND) {
                                    packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
                                } else if ((scratch.ptr->tile_flags & TOWN_FADE_FLAGS) == TOWN_FADE_FLAGS) {
                                    s32 overlay_color;
                                    s32 xy1;
                                    s32 xy2;
                                    u32 xy3;

                                    /* Save XY1..3 before the flat quad overwrites the texture slots and XY1. */
                                    xy1 = packet->xy1;
                                    xy2 = packet->xy2;
                                    xy3 = packet->xy3;
                                    packet->uv_clut.word = xy1;
                                    packet->xy1 = xy2;
                                    packet->uv_page.word = xy3;
                                    overlay_color = scratch.ptr->scan.flat_color;
                                    setlen(packet, GPU_POLY_F4_LENGTH);
                                    packet->color.word = overlay_color;
                                    packet = queue_tile_packet(&scratch.ptr->scan, packet);

                                    /* Prepending the mode here makes the GPU see it before the flat quad. */
                                    setlen(packet, one); /* GPU_DRAW_TPAGE_LENGTH */
                                    packet->color.word = TOWN_DRAW_MODE_COMMAND
                                                       | (scratch.ptr->draw_mode & TOWN_DRAW_MODE_MASK);
                                }
                                packet = queue_tile_packet(&scratch.ptr->scan, packet);

                                /* Only a drawn face with low nibble 1 uses the high nibble as a skip. */
                                group_counts = scratch.ptr->group_counts;
                                if ((group_counts & LIT_GROUP_COUNT_MASK) == one) {
                                    if (tile_face_sign(scratch.ptr->face_flags) < 0) {
                                        break;
                                    }
                                    polygon += ((u32)group_counts >> LIT_FACES_BEHIND_SHIFT) + 1;
                                    continue;
                                }
                                polygon++;
                                continue;
                            }

                            /* Back faces with negative normal Z take the single-record path. */
                            if (normals[scratch.ptr->face_attr.parts.x].vz < 0) {
                                if (scratch.ptr->group_counts == one
                                    && tile_face_sign(scratch.ptr->face_flags) < 0) {
                                    break;
                                }
                                polygon++;
                                continue;
                            }

                            /* Other back faces stop on a last flag with a zero skip count.
                             * Otherwise they step by the low nibble, even when it is zero. */
                            group_counts = scratch.ptr->group_counts;
                            if (!(group_counts & LIT_FACES_BEHIND_MASK)
                                && tile_face_sign(scratch.ptr->face_flags) < 0) {
                                break;
                            }
                            polygon += group_counts & LIT_GROUP_COUNT_MASK;
                            continue;
                        }

                        /* With no UV/page word the scratch copy is stale. Read the face itself. */
                        if (polygon->uv3_flags.parts.group_counts == one && polygon->uv3_flags.parts.flags < 0) {
                            break;
                        }
                        polygon++;
                    }

                    /* Finish the whole model before checking the packet budget. */
                    if (scratch.ptr->packet_limit < (u8 *)packet) {
                        finish_town_tiles(render_state, packet, scratch.ptr);
                        return;
                    }
                }
                scratch.ptr->scan.column++;
                scratch.ptr->scan.min_x.word += TILE_SIZE;
            }

            scratch.ptr->scan.scan_y += TILE_SIZE;
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                retire_tile_edge(scratch.ptr, edge_index);
            }
        } while (scratch.ptr->edge_count != 0);
    }
    finish_town_tiles(render_state, packet, scratch.ptr);
}

enum TownEmptyTiles {
    EMPTY_TILE_BUCKET = GPU_ORDER_DEPTH_BASE + TOWN_TILE_DEPTHS - 1,
    FULL_TEXTURE_WINDOW_SIZE = 256,
    EMPTY_TILE_TEXTURE_SIZE = 64,
    EMPTY_TILE_PAGE = 0x2D,
    EMPTY_TILE_CLUT = CLUT_ID(16, 471)
};

static __inline__ void *prepare_empty_tiles(MapQuadScratch *scratch, GameWork *game_work) {
    MapGrid *grid = &game_work->map;
    GpuContext *buffer;

    scratch->normal.vz = -ONE;
    scratch->normal.vx = 0;
    scratch->normal.vy = 0;

    /* All quads and both texture windows share the last town tile bucket. */
    buffer = game_work->draw_buffer;
    scratch->chain_tag = &buffer->orderTag[EMPTY_TILE_BUCKET];

    /* The masks give the last column and row. world_width and world_height measure the full spans. */
    scratch->x_shift = grid->shiftX;
    scratch->y_shift = grid->shiftY;
    scratch->world_width = TILE_SIZE << scratch->x_shift;
    scratch->world_height = TILE_SIZE << scratch->y_shift;
    scratch->column_mask = grid->maskX;
    scratch->row_mask = grid->maskY;

    scratch->uv_scroll = (game_work->frame_counter >> 1) & (EMPTY_TILE_TEXTURE_SIZE - 1);
    return buffer->packetCursor;
}

static __inline__ void *queue_tile_window(MapQuadScratch *scratch, DR_MODE *packet, RECT *window) {
    SetDrawMode(packet, 0, GPU_DITHER_OFF, BLEND_ADD, window);
    AddPrim(scratch->chain_tag, packet);
    return packet + 1;
}

static __inline__ void start_empty_tile_edge(MapQuadScratch *scratch, s32 i) {
    if (scratch->edges[i].state == TOWN_EDGE_WAITING
        && scratch->edges[i].start_y <= scratch->scan_y) {
        scratch->edges[i].state = TOWN_EDGE_ACTIVE;
    }
}

static __inline__ void include_empty_edge_x(MapQuadScratch *scratch, s32 x) {
    scratch->edge_x = x;
    if (scratch->edge_x < scratch->min_x) {
        scratch->min_x = scratch->edge_x;
    }
    if (scratch->edge_x > scratch->max_x) {
        scratch->max_x = scratch->edge_x;
    }
}

/* An edge can cross several columns within one row. Include both ends of the step. */
static __inline__ void include_empty_edge_step(MapQuadScratch *scratch, s32 i) {
    include_empty_edge_x(scratch, scratch->edges[i].x);
    scratch->edges[i].error += scratch->edges[i].error_inc;
    if (scratch->edges[i].error >= 0) {
        do {
            scratch->edges[i].x += scratch->edges[i].x_inc;
            scratch->edges[i].remaining_x -= TILE_SIZE;
            scratch->edges[i].error -= scratch->edges[i].error_dec;
        } while (scratch->edges[i].remaining_x > 0 && scratch->edges[i].error >= 0);
    }
    include_empty_edge_x(scratch, scratch->edges[i].x);
}

static __inline__ void retire_empty_tile_edge(MapQuadScratch *scratch, s32 i) {
    if (scratch->edges[i].state > TOWN_EDGE_WAITING) {
        scratch->edges[i].remaining -= TILE_SIZE;
        if (scratch->edges[i].remaining <= 0) {
            scratch->edges[i].state = TOWN_EDGE_DONE;
            scratch->edge_count--;
        }
    }
}

/* Pad the span by half a cell. Clamp the source row and keep world Y for projection. */
static __inline__ void start_empty_tile_row(MapQuadScratch *scratch) {
    scratch->min_x = (scratch->min_x - TILE_SIZE / 2) & ~(TILE_SIZE - 1);
    scratch->max_x = (scratch->max_x + TILE_SIZE / 2) & ~(TILE_SIZE - 1);

    scratch->cell_x = scratch->min_x / TILE_SIZE;
    scratch->row_base = scratch->scan_y / TILE_SIZE;
    if (scratch->row_base < 0) {
        scratch->row_base = 0;
    } else if (scratch->row_base >= scratch->row_mask) {
        scratch->row_base = scratch->row_mask << scratch->x_shift;
    } else {
        scratch->row_base <<= scratch->x_shift;
    }
}

/* Repeat the first or last four columns beyond the corresponding side of the grid. */
static __inline__ s32 is_town_cell_empty(MapQuadScratch *scratch, const u16 *cells) {
    if (scratch->cell_x < 0) {
        scratch->cell_index = scratch->row_base + (scratch->cell_x & TOWN_REPEAT_MASK);
    } else if (scratch->cell_x >= scratch->column_mask) {
        scratch->cell_index = scratch->row_base + scratch->column_mask
                           + (scratch->cell_x & TOWN_REPEAT_MASK) - TOWN_REPEAT_MASK;
    } else {
        scratch->cell_index = scratch->row_base + scratch->cell_x;
    }

    /* The slot is only borrowed here. Even a flag alone makes the cell occupied. */
    scratch->shade = cells[scratch->cell_index];
    return scratch->shade == 0;
}

/* Lay out a ground-level square and test the winding of its first three corners. */
static __inline__ void project_empty_tile_triangle(MapQuadScratch *scratch) {
    u16 vertex_x;
    s32 top_y;
    u16 bottom_y;
    s32 coord_copy;

    vertex_x = scratch->min_x;
    top_y = (u16)scratch->scan_y;
    scratch->vertices[0].z = scratch->vertices[1].z = scratch->vertices[2].z =
        scratch->vertices[3].z = 0;

    bottom_y = top_y;
    /* BYTES: Direct stores give the same corners but drop a Y copy and reverse the Y store order. */
    coord_copy = top_y;
    top_y = coord_copy;
    top_y = coord_copy;
    top_y = coord_copy;
    coord_copy = vertex_x;
    vertex_x = coord_copy;
    vertex_x = coord_copy;
    vertex_x = coord_copy;
    coord_copy = 0;

    scratch->vertices[0].x = scratch->vertices[2].x = vertex_x;
    vertex_x += TILE_SIZE;
    bottom_y += TILE_SIZE;
    scratch->vertices[1].x = scratch->vertices[3].x = vertex_x;
    scratch->vertices[2].y = scratch->vertices[3].y = bottom_y;
    scratch->vertices[0].y = scratch->vertices[1].y = top_y;

    gte_ldv3(scratch->vertices, &scratch->vertices[1], &scratch->vertices[2]);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&scratch->clip_area);
}

static __inline__ s32 empty_quad_average(s32 triangle, s32 fourth, s32 bias) {
    return (triangle + (triangle << 1) + fourth + bias) >> 2;
}

static __inline__ void finish_empty_tile_projection(MapQuadScratch *scratch, POLY_FT4 *quad) {
    /* RTPT leaves the third corner's depth cue in IR0. AVSZ3 averages the three depths. */
    gte_stsxy3_g3(quad);
    gte_stdp(&scratch->shade);
    gte_avsz3();
    gte_stotz(&scratch->depth);

    gte_ldv0(&scratch->vertices[3]);
    gte_rtps();
    gte_stsxy(&quad->x3);
    gte_stdp(&scratch->last_shade);
    gte_stszotz(&scratch->last_depth);

    /* Round the average depth up and clamp it. Neither average selects the bucket or controls lighting. */
    scratch->depth = empty_quad_average(scratch->depth, scratch->last_depth, 3);
    if (scratch->depth >= GPU_ORDER_DEPTH_COUNT) {
        scratch->depth = GPU_ORDER_DEPTH_COUNT - 1;
    }
    scratch->shade = empty_quad_average(scratch->shade, scratch->last_shade, 0);
}

static __inline__ void finish_empty_tile_packet(MapQuadScratch *scratch, POLY_FT4 *quad) {
    s32 vertex_z;

    /* Lighting takes its cue from the fourth corner's signed Z, which this pass sets to zero. */
    gte_ldv0(&scratch->normal);
    gte_ldrgb(&scratch->color);
    vertex_z = (s16)scratch->vertices[3].z;
    gte_ldir0(vertex_z > 0 ? vertex_z << 2 : 0);
    setlen(quad, GPU_POLY_FT4_LENGTH);
    gte_ncds_b();
    gte_strgb(&quad->color.word);

    /* Every two frames the corners' U advances one texel and their V retreats one, modulo the window. V is a
     * byte, so past scroll 0 it runs down from 256 - scroll to 63 - scroll across the quad. */
    quad->u0 = quad->u2 = scratch->uv_scroll;
    quad->u1 = quad->u3 = scratch->uv_scroll + EMPTY_TILE_TEXTURE_SIZE - 1;
    quad->v0 = quad->v1 = -scratch->uv_scroll;
    quad->v2 = quad->v3 = EMPTY_TILE_TEXTURE_SIZE - 1 - scratch->uv_scroll;
    quad->tpage = EMPTY_TILE_PAGE;
    quad->clut = EMPTY_TILE_CLUT;

    quad->color.c.r >>= 1;
    quad->color.c.g >>= 1;
    quad->color.c.b >>= 1;
}

/* Scan the camera footprint again to fill empty town cells with half-bright, scrolling quads. */
void draw_empty_map_cell_quads(u8 *packet_limit) {
    MapQuadScratch *scratch;
    GameWork *game_work;
    u16 *cell_table;
    GpuRectBuffer texture_window;
    void *packet;

    scratch = (MapQuadScratch *)0x1F800000;
    game_work = &g_game_work;
    packet = prepare_empty_tiles(scratch, game_work);
    scratch->color = game_work->view.tint.word;

    /* The GPU follows the links in reverse insertion order. This full window comes after the quads. */
    texture_window.words[0] = 0;
    texture_window.words[1] = RECT_WORD(FULL_TEXTURE_WINDOW_SIZE, FULL_TEXTURE_WINDOW_SIZE);
    cell_table = game_work->map.cells;
    packet = queue_tile_window(scratch, packet, &texture_window.rect);

    /* Reuse the model pass outline. Only nonhorizontal edges contribute to the scan. */
    scratch->edge_count = TOWN_OUTLINE_EDGES;
    scratch->scan_y = init_polygon_edges(game_work->view.outline, scratch->edges, &scratch->edge_count);

    if (scratch->edge_count != 0) {
        s32 edge_index;

        do {
            /* Activate waiting edges before collecting this row's span. */
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                start_empty_tile_edge(scratch, edge_index);
            }

            scratch->min_x = TOWN_X_EXTREME_SENTINEL;
            scratch->max_x = -TOWN_X_EXTREME_SENTINEL;
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                if (scratch->edges[edge_index].state > TOWN_EDGE_WAITING) {
                    include_empty_edge_step(scratch, edge_index);
                }
            }
            start_empty_tile_row(scratch);

            /* Project empty cells and emit a quad only for strictly positive projected area. */
            while (scratch->min_x <= scratch->max_x) {
                if (is_town_cell_empty(scratch, cell_table)) {
                    project_empty_tile_triangle(scratch);
                    if (scratch->clip_area > 0) {
                        POLY_FT4 *quad = packet;
                        u8 *packet_end;

                        finish_empty_tile_projection(scratch, quad);
                        finish_empty_tile_packet(scratch, quad);
                        addPrim(scratch->chain_tag, quad);
                        packet = quad + 1;

                        /* Equality still permits another quad. Overrun skips the rest of the scan. */
                        packet_end = packet;
                        if (packet_limit < packet_end) {
                            goto done;
                        }
                    }
                }
                scratch->cell_x++;
                scratch->min_x += TILE_SIZE;
            }

            /* A scanned edge leaves the count after its last row. */
            scratch->scan_y += TILE_SIZE;
            for (edge_index = TOWN_OUTLINE_EDGES - 1; edge_index >= 0; edge_index--) {
                retire_empty_tile_edge(scratch, edge_index);
            }
        } while (scratch->edge_count != 0);
    }

done:
    /* Prepend the window of the tile texture on every exit, even if no quad was drawn. */
    texture_window.words[1] = RECT_WORD(EMPTY_TILE_TEXTURE_SIZE, EMPTY_TILE_TEXTURE_SIZE);
    texture_window.words[0] = 0;
    packet = queue_tile_window(scratch, packet, &texture_window.rect);
    game_work->draw_buffer->packetCursor = packet;
}
