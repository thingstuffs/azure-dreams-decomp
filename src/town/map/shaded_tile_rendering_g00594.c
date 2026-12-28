#include "slus/map_state.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
/* Shaded tile rendering. */
#include "town/map/shaded_tile_rendering_g00594.h"
#include "town/map/wide_culling_data.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/lit_mesh.h"
#include "town/map.h"
#include "engine/graphics.h"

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

/* Render visible town map tiles as shaded polygons in the ordering table. */
void render_shaded_map_tiles(void) {
    GameView *view_params;
    GameState *game;
    MapRuntimeState *scene_state_2;
    s32 width_shift;
    s32 height_shift;
    s32 max_column;
    s32 max_row;
    s32 flat_color;
    s32 base_color;
    u32 *ordering_table;
    u8 draw_mode;
    u32 draw_flags;
    MapVertex *vertices;
    SVECTOR *normals;
    s32 work_bits;
    s32 work_value;
    u16 half_y;
    s32 y_shift;
    s32 edge_index;
    u16 *tile_map;
    LitMeshQuadPacket *packet;
    SVECTOR *view_bounds;
    MapGrid *map_data;
    const MapTileTextureCoords *tile_uvs;
    LitMeshFace *polygon;
    u32 packed_xy;
    u32 coord_offset;
    ScanEdge *edges;
    u16 *edge_count;
    GpuContext *render_buffer;
    s32 one;
    ScratchAddress scratch;
    s32 *vertex_input;
    GameWork *render_state;

    render_state = &g_game_work;
    map_data = &render_state->map;
    tile_map = render_state->map.cells;
    vertices = map_data->vertices;
    normals = map_data->surface_planes;
    SetColorMatrix(&render_state->view.color_matrix);
    view_params = &render_state->view;
    SetFogFar(view_params->fog_far, view_params->projection_distance);
    scratch = (ScratchAddress) { (ShadedTileScratch *)0x1F800000 };
    SetLightMatrix(&render_state->view.light_matrix);
    if (map_wide_culling[0] != 0) {
        render_state->view.clip_y = -0xB8;
        render_state->view.clip_height = 0x1DA;
    } else {

        render_state->view.clip_y = -0x88;
        render_state->view.clip_height = 0x1AA;
    }
    view_bounds = render_state->view.outline;
    build_screen_outline(&render_state->view, view_bounds, 0);
    edges = (ScanEdge *)(scratch.address | 0x1C);
    base_color = render_state->view.tint.word;
    edge_count = (u16 *)(scratch.address | 0x174);
    scratch.ptr->scan.color = base_color;
    ordering_table = &render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    width_shift = map_data->shiftX;
    height_shift = map_data->shiftY;
    max_column = map_data->maskX;
    max_row = map_data->maskY;
    game = GAME_STATE;
    flat_color = game->options.option_color;
    draw_mode = game->options.draw_mode;
    draw_flags = game->options.blend_enabled;
    scratch.ptr->scan.x_shift = width_shift;
    scratch.ptr->blend_enabled = draw_flags;
    scratch.ptr->scan.ordering_table = ordering_table;
    scratch.ptr->scan.y_shift = height_shift;
    scratch.ptr->scan.map_width = 0x40 << scratch.ptr->scan.x_shift;
    scratch.ptr->scan.column_mask = max_column;
    scratch.ptr->scan.row_mask = max_row;
    scratch.ptr->scan.flat_color = flat_color;
    scratch.ptr->draw_mode = draw_mode;
    render_buffer = render_state->draw_buffer;
    scratch.ptr->scan.map_height = 0x40 << scratch.ptr->scan.y_shift;
    packet = render_buffer->packetCursor;
    scratch.ptr->scan.last_normal = 0xFFFF;
    scratch.ptr->edge_count = 4;
    /* The map may fill 80 per cent of the packet storage from here. */
    scratch.ptr->packet_limit = (u8 *)packet + sizeof(render_buffer->packets) * 80 / 100;
    scratch.ptr->scan.scan_y = init_polygon_edges(view_bounds, edges, edge_count);
    if (scratch.ptr->edge_count != 0) {
        one = 1;
        vertex_input = &scratch.ptr->scan.v[0].xy;
        tile_uvs = &map_tile_uvs;
        do {
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch.ptr->scan.edges[edge_index].state == 0) {
                    if (scratch.ptr->scan.edges[edge_index].start_y <= scratch.ptr->scan.scan_y) {
                        scratch.ptr->scan.edges[edge_index].state = one;
                    }
                }
            }
            scratch.ptr->scan.min_x.word = 0x7FFF;
            scratch.ptr->scan.max_x = -0x7FFF;
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch.ptr->scan.edges[edge_index].state > 0) {
                    scratch.ptr->scan.edge_x = scratch.ptr->scan.edges[edge_index].x;
                    if (scratch.ptr->scan.edge_x < scratch.ptr->scan.min_x.word) {
                        scratch.ptr->scan.min_x.word = scratch.ptr->scan.edge_x;
                    }
                    if (scratch.ptr->scan.edge_x > scratch.ptr->scan.max_x) {
                        scratch.ptr->scan.max_x = scratch.ptr->scan.edge_x;
                    }
                    scratch.ptr->scan.edges[edge_index].error += scratch.ptr->scan.edges[edge_index].error_inc;
                    if (scratch.ptr->scan.edges[edge_index].error >= 0) {
                        do {
                            scratch.ptr->scan.edges[edge_index].x += scratch.ptr->scan.edges[edge_index].x_inc;
                            scratch.ptr->scan.edges[edge_index].remaining_x -= 0x40;
                            scratch.ptr->scan.edges[edge_index].error -= scratch.ptr->scan.edges[edge_index].error_dec;
                        } while (scratch.ptr->scan.edges[edge_index].remaining_x > 0 && scratch.ptr->scan.edges[edge_index].error >= 0);
                    }
                    scratch.ptr->scan.edge_x = scratch.ptr->scan.edges[edge_index].x;
                    if (scratch.ptr->scan.edge_x < scratch.ptr->scan.min_x.word) {
                        scratch.ptr->scan.min_x.word = scratch.ptr->scan.edge_x;
                    }
                    if (scratch.ptr->scan.edge_x > scratch.ptr->scan.max_x) {
                        scratch.ptr->scan.max_x = scratch.ptr->scan.edge_x;
                    }
                }
            }
            scratch.ptr->scan.min_x.word = (scratch.ptr->scan.min_x.word - 0x20) & ~0x3F;
            scratch.ptr->scan.max_x = (scratch.ptr->scan.max_x + 0x20) & ~0x3F;
            scratch.ptr->scan.column = scratch.ptr->scan.min_x.word / 64;
            scratch.ptr->scan.row_base = scratch.ptr->scan.scan_y / 64;
            if (scratch.ptr->scan.row_base < 0) {
                scratch.ptr->scan.row_base = 0;
            } else if (scratch.ptr->scan.row_base >= scratch.ptr->scan.row_mask) {
                scratch.ptr->scan.row_base = scratch.ptr->scan.row_mask << scratch.ptr->scan.x_shift;
            } else {
                scratch.ptr->scan.row_base <<= scratch.ptr->scan.x_shift;
            }

            if (scratch.ptr->scan.min_x.word <= scratch.ptr->scan.max_x) {
                while (1) {
                    if (scratch.ptr->scan.column < 0) {
                        scratch.ptr->scan.cell_index = scratch.ptr->scan.row_base + (scratch.ptr->scan.column & 3);
                    } else if (scratch.ptr->scan.column >= scratch.ptr->scan.column_mask) {
                        scratch.ptr->scan.cell_index = scratch.ptr->scan.row_base + scratch.ptr->scan.column_mask + (scratch.ptr->scan.column & 3) - 3;
                    } else {
                        scratch.ptr->scan.cell_index = scratch.ptr->scan.row_base + scratch.ptr->scan.column;
                    }
                    scratch.ptr->scan.tile_index = tile_map[scratch.ptr->scan.cell_index] & TOWN_CELL_MODEL_MASK;
                    if (scratch.ptr->scan.tile_index != 0) {
                        scratch.ptr->tile_flags = tile_map[scratch.ptr->scan.cell_index] & (TOWN_CELL_SEE_THROUGH | TOWN_CELL_CAN_FADE);
                        if (scratch.ptr->tile_flags != 0) {
                            scratch.ptr->scan.v[0].z = scratch.ptr->scan.v[1].z = scratch.ptr->scan.v[2].z =
                                scratch.ptr->scan.v[3].z = 0;
                            scratch.ptr->scan.v[0].xy = (u16) scratch.ptr->scan.min_x.word | (scratch.ptr->scan.scan_y << 0x10);
                            scratch.ptr->scan.v[1].xy = ((u16) (scratch.ptr->scan.min_x.word + 0x40))
                                | (scratch.ptr->scan.scan_y << 0x10);
                            scratch.ptr->scan.v[2].xy = (u16) scratch.ptr->scan.min_x.word | ((scratch.ptr->scan.scan_y + 0x40) << 0x10);
                            scratch.ptr->scan.v[3].xy = ((u16) (scratch.ptr->scan.min_x.word + 0x40))
                                | ((scratch.ptr->scan.scan_y + 0x40) << 0x10);
                            gte_ldv3(vertex_input, &scratch.ptr->scan.v[1], &scratch.ptr->scan.v[2]);
                            packet->color.word = 0x2C404040;
                            gte_rtpt_b();
                            gte_avsz3();
                            gte_stotz(&scratch.ptr->scan.depth);
                            gte_stsxy3_g3(packet);
                            gte_ldv0(&scratch.ptr->scan.v[3]);
                            packet->uv_clut.word = map_tile_uvs.uv0_clut.word;
                            gte_rtps_b();
                            gte_stsxy(&packet->xy3);
                            packet->uv_page.word = tile_uvs->uv1_tpage.word;
                            packet->uv2 = tile_uvs->uv2.uv;
                            packet->uv3 = tile_uvs->uv3.uv;
                            gte_stszotz(&scratch.ptr->scan.fourth_depth);
                            scratch.ptr->scan.depth = ((scratch.ptr->scan.depth + scratch.ptr->scan.depth * 2 + scratch.ptr->scan.fourth_depth + 3) >> 2) + 4;
                            if ((u32)scratch.ptr->scan.depth >= 0x200) {
                                scratch.ptr->scan.depth = 0x1FF;
                            }
                            setlen(packet, GPU_POLY_FT4_LENGTH);
                            addPrim(scratch.ptr->scan.ordering_table + scratch.ptr->scan.depth, packet);
                            packet++;
                        }
                        scratch.ptr->scan.cell_height = 0;
                        polygon = map_data->cell_faces[scratch.ptr->scan.tile_index];
                        for (;;) {
                            if (polygon->uv_page != 0) {
                                work_value = polygon->normal_uv2.word;
                                packed_xy = (u16) scratch.ptr->scan.min_x.word;
                                scratch.ptr->face_attr.word = work_value;
                                work_value = polygon->vertex_indices[0];
                                work_bits = polygon->uv3_flags.word;
                                *(s32 *)&scratch.ptr->face_uv3 = work_bits;
                                work_value = vertices[work_value].xy.word;
                                work_bits = (u16)scratch.ptr->scan.cell_height;
                                scratch.ptr->vtx.word = work_value;
                                work_value = polygon->vertex_indices[0];
                                coord_offset = scratch.ptr->vtx.parts.x;
                                work_value <<= 3;
                                work_value += (s32)vertices;
                                packed_xy += coord_offset;
                                work_value = (u16)((MapVertex *)work_value)->z;
                                packed_xy &= 0xFFFF;
                                work_value -= work_bits;
                                scratch.ptr->scan.v[0].z = work_value;
                                work_value = scratch.ptr->vtx.parts.y;
                                work_bits = scratch.ptr->scan.scan_y;
                                y_shift = work_value << 0x10;
                                work_value = polygon->vertex_indices[1];
                                y_shift >>= 0x10;
                                work_bits += y_shift;
                                work_bits <<= 0x10;
                                packed_xy |= work_bits;
                                scratch.ptr->scan.v[0].xy = packed_xy;
                                packed_xy = (u16) scratch.ptr->scan.min_x.word;
                                work_bits = (u16)scratch.ptr->scan.cell_height;
                                work_value = vertices[work_value].xy.word;
                                scratch.ptr->vtx.word = work_value;
                                work_value = polygon->vertex_indices[1];
                                coord_offset = scratch.ptr->vtx.parts.x;
                                work_value <<= 3;
                                work_value += (s32)vertices;
                                packed_xy += coord_offset;
                                work_value = (u16)((MapVertex *)work_value)->z;
                                packed_xy &= 0xFFFF;
                                work_value -= work_bits;
                                scratch.ptr->scan.v[1].z = work_value;
                                work_value = scratch.ptr->vtx.parts.y;
                                work_bits = scratch.ptr->scan.scan_y;
                                y_shift = work_value << 0x10;
                                work_value = polygon->vertex_indices[2];
                                y_shift >>= 0x10;
                                work_bits += y_shift;
                                work_bits <<= 0x10;
                                packed_xy |= work_bits;
                                scratch.ptr->scan.v[1].xy = packed_xy;
                                packed_xy = (u16) scratch.ptr->scan.min_x.word;
                                work_value = vertices[work_value].xy.word;
                                scratch.ptr->vtx.word = work_value;
                                work_value = scratch.ptr->vtx.parts.x;
                                half_y = ((volatile ShadedTileScratch *)(scratch.ptr))->vtx.parts.y;
                                work_bits = half_y;
                                packed_xy += work_value;
                                packed_xy &= 0xFFFF;
                                work_bits <<= 0x10;
                                work_value = scratch.ptr->scan.scan_y;
                                work_bits >>= 0x10;
                                work_value += work_bits;
                                work_value <<= 0x10;
                                packed_xy |= work_value;
                                scratch.ptr->scan.v[2].xy = packed_xy;
                                scratch.ptr->scan.v[2].z = vertices[polygon->vertex_indices[2]].z - scratch.ptr->scan.cell_height;
                                gte_ldv3(vertex_input, &scratch.ptr->scan.v[1], &scratch.ptr->scan.v[2]);
                                gte_rtpt();
                                gte_nclip();
                                gte_stopz(&scratch.ptr->scan.clip_area);
                                if (scratch.ptr->scan.clip_area >= 0) {
                                    scratch.ptr->scan.v[3].z = vertices[polygon->vertex_indices[3]].z - scratch.ptr->scan.cell_height;
                                    gte_stsxy3_g3(packet);
                                    gte_avsz3();
                                    gte_stotz(&scratch.ptr->scan.depth);
                                    if (scratch.ptr->scan.last_normal != scratch.ptr->face_attr.parts.x) {
                                        scratch.ptr->scan.last_normal = scratch.ptr->face_attr.parts.x;
                                        gte_ldrgb(scratch.ptr);
                                        gte_ldv0(&normals[scratch.ptr->scan.last_normal]);
                                        gte_nccs();
                                        gte_strgb(&scratch.ptr->scan.lit_color);
                                    }
                                    work_value = polygon->vertex_indices[3];
                                    packed_xy = (u16) scratch.ptr->scan.min_x.word;
                                    work_value = vertices[work_value].xy.word;
                                    scratch.ptr->vtx.word = work_value;
                                    work_value = scratch.ptr->vtx.parts.x;
                                    half_y = ((volatile ShadedTileScratch *)(scratch.ptr))->vtx.parts.y;
                                    work_bits = half_y;
                                    packed_xy += work_value;
                                    packed_xy &= 0xFFFF;
                                    work_bits <<= 0x10;
                                    work_value = scratch.ptr->scan.scan_y;
                                    work_bits >>= 0x10;
                                    work_value += work_bits;
                                    work_value <<= 0x10;
                                    packed_xy |= work_value;
                                    scratch.ptr->scan.v[3].xy = packed_xy;
                                    gte_ldv0(&scratch.ptr->scan.v[3]);
                                    packet->uv_clut.word = polygon->uv_clut;
                                    gte_rtps_b();
                                    packet->uv_page.word = polygon->uv_page;
                                    packet->uv2 = scratch.ptr->face_attr.parts.y;
                                    packet->uv3 =
                                        scratch.ptr->face_uv3;
                                    gte_stsxy(&packet->xy3);
                                    gte_stszotz(&scratch.ptr->scan.fourth_depth);
                                    scratch.ptr->scan.depth = (scratch.ptr->scan.depth + scratch.ptr->scan.depth * 2 + scratch.ptr->scan.fourth_depth + 3) >> 2;
                                    if ((u32)scratch.ptr->scan.depth >= 0x200) {
                                        scratch.ptr->scan.depth = 0x1FF;
                                    }
                                    /* The face is level and looks up: x and y of its normal are 0. */
                                    /* BYTES: x and y of the normal are tested as one word; two member tests load two halfwords. */
                                    if (((scratch.ptr->scan.depth < 0x1C1) || ((s32)(scratch.ptr->scan.v[0].z << 0x10) >= 0)
                                        || (normals[scratch.ptr->scan.last_normal].vz < 0
                                            && !(*(s32 *)&normals[scratch.ptr->scan.last_normal].vx & 0x0FFF0FFF)))
                                        && ((u32) scratch.ptr->scan.depth < 0x200U)) {
                                        setlen(packet, GPU_POLY_FT4_LENGTH);
                                        packet->color.word =
                                            scratch.ptr->scan.lit_color;
                                        if (scratch.ptr->face_flags & 1) {
                                            packet->color.c.code |= GPU_CODE_SEMI_TRANS;
                                        } else {
                                            if ((scratch.ptr->tile_flags & (TOWN_CELL_SEE_THROUGH | TOWN_CELL_CAN_FADE))
                                                == (TOWN_CELL_SEE_THROUGH | TOWN_CELL_CAN_FADE)) {
                                                work_value = packet->xy1;
                                                work_bits = packet->xy2;
                                                packed_xy = packet->xy3;
                                                packet->uv_clut.word = work_value;
                                                packet->xy1 = work_bits;
                                                packet->uv_page.word = packed_xy;
                                                work_bits = scratch.ptr->scan.flat_color;
                                                work_value = 5;
                                                setlen(packet, work_value);
                                                packet->color.word =
                                                    work_bits;
                                                addPrim(scratch.ptr->scan.ordering_table + scratch.ptr->scan.depth, packet);
                                                packet++;
                                                setlen(packet, one);
                                                packet->color.word = 0xE1000000 | (scratch.ptr->draw_mode & 0x9FF);
                                            }
                                        }

                                        addPrim(scratch.ptr->scan.ordering_table + scratch.ptr->scan.depth, packet);
                                        packet++;
                                        work_bits = scratch.ptr->group_counts;
                                        if ((work_bits & 0xF) == one) {
                                            work_value = scratch.ptr->face_flags;
                                            work_value <<= 0x18;
                                            if (work_value >= 0) {
                                                work_bits = (u32) work_bits >> 4;
                                                polygon += work_bits + 1;
                                                continue;
                                            }
                                            break;
                                        }
                                        polygon++;
                                        continue;
                                    }
                                    break;
                                }
                                if (normals[scratch.ptr->face_attr.parts.x].vz < 0) {
                                    if (scratch.ptr->group_counts != one
                                        || (s32) scratch.ptr->face_flags << 0x18 >= 0) {
                                        polygon++;
                                        continue;
                                    }
                                    break;
                                }
                                work_bits = scratch.ptr->group_counts;
                                if ((work_bits & 0xF0) || (s32) scratch.ptr->face_flags << 0x18 >= 0) {
                                    work_bits &= 0xF;
                                    polygon += work_bits;
                                    continue;
                                }
                                break;
                            }
                            if (polygon->uv3_flags.parts.group_counts != one || polygon->uv3_flags.parts.flags >= 0) {
                                polygon++;
                                continue;
                            }
                            break;
                        }
                        if (scratch.ptr->packet_limit < (u8 *)packet) {
                            MapRuntimeState *scene_state;

                            render_state->draw_buffer->packetCursor = packet;
                            scene_state = &map_runtime_state;
                            if ((scene_state->scene_selector == 0xC) &&
                                (scene_state->map_index < 0x25 || scene_state->map_index > 0x29)
                                && (scene_state->map_index != 0x34)) {
                                draw_empty_map_cell_quads(scratch.ptr->packet_limit);
                            }
                            return;
                        }
                    }
                    scratch.ptr->scan.column++;
                    scratch.ptr->scan.min_x.word += 0x40;
                    if (scratch.ptr->scan.min_x.word > scratch.ptr->scan.max_x) {
                        break;
                    }
                }
            }
            scratch.ptr->scan.scan_y += 0x40;
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch.ptr->scan.edges[edge_index].state > 0) {
                    scratch.ptr->scan.edges[edge_index].remaining -= 0x40;
                    if (scratch.ptr->scan.edges[edge_index].remaining <= 0) {
                        scratch.ptr->scan.edges[edge_index].state = -1;
                        scratch.ptr->edge_count--;
                    }
                }
            }
        } while (scratch.ptr->edge_count != 0);
    }
    render_state->draw_buffer->packetCursor = packet;
    scene_state_2 = &map_runtime_state;
    if ((scene_state_2->scene_selector == 0xC) &&
        (scene_state_2->map_index < 0x25 || scene_state_2->map_index > 0x29)
        && (scene_state_2->map_index != 0x34)) {
        draw_empty_map_cell_quads(scratch.ptr->packet_limit);
    }
}

/* Draw textured quads for empty cells in the visible map region. */
void draw_empty_map_cell_quads(u8 *packet_limit)
{
    MapQuadScratch *scratch;
    GameWork *state;
    MapGrid *map_bounds;
    GpuContext *render_state;
    u16 *cell_table;
    s32 edge_active;
    DungeonVertex *vertices;
    GpuRectBuffer draw_rect;
    s32 x_shift;
    s32 y_shift;
    s32 map_height;
    s32 bound_x;
    s32 bound_y;
    s32 edge_index;
    s32 cell_x;
    s32 uv_bottom;
    s32 min_x;
    s32 x;
    s32 row;
    s32 row_bound;
    s32 row_base;
    s32 col_bound;
    s32 edge_error;
    s32 shade_factor;
    s32 cell_index;
    s32 tri_avg;
    s32 twice_avg;
    s32 last_value;
    u16 bottom_y;
    s32 uv_scroll;
    s32 uv_left;
    s32 uv_right;
    s32 uv_top;
    s32 v_scroll;
    u32 red;
    SVECTOR *clip_vertices;
    s32 vertex_z;
    s32 top_y;
    s32 coord_copy;
    u16 cell_id;
    u16 vertex_x;
    u8 *packet;
    POLY_FT4 *quad;
    s32 edge_done;
    u32 *chain_addr;

    scratch = (MapQuadScratch *)0x1F800000;

    scratch->normal.vz = -0x1000;

    state = &g_game_work;
    map_bounds = &state->map;
    scratch->normal.vx = 0;
    scratch->normal.vy = 0;
    render_state = g_game_work.draw_buffer;
    x_shift = map_bounds->shiftX;
    y_shift = map_bounds->shiftY;
    chain_addr = &render_state->orderTag[527];
    scratch->chain_tag = chain_addr;
    scratch->y_shift = y_shift;
    scratch->x_shift = x_shift;
    scratch->world_width = 0x40 << x_shift;
    bound_x = map_bounds->maskX;
    bound_y = map_bounds->maskY;
    uv_scroll = (state->frame_counter >> 1) & 0x3F;
    map_height = 0x40 << y_shift;
    scratch->world_height = map_height;
    scratch->column_mask = bound_x;
    scratch->row_mask = bound_y;
    scratch->uv_scroll = uv_scroll;

    packet = render_state->packetCursor;
    scratch->color = state->view.tint.word;
    draw_rect.words[0] = 0;
    draw_rect.words[1] = RECT_WORD(0x100, 0x100);
    cell_table = state->map.cells;
    SetDrawMode(packet, 0, 0, 0x20, &draw_rect.rect);
    AddPrim(scratch->chain_tag, packet);
    packet += sizeof(DR_MODE);
    scratch->edge_count = 4;
    clip_vertices = g_game_work.view.outline;
    scratch->scan_y =
        init_polygon_edges(clip_vertices,
                      scratch->edges,
                      &scratch->edge_count);

    if (scratch->edge_count != 0) {
        edge_active = 1;
        vertices = scratch->vertices;
        do {
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if ((scratch->edges[edge_index].state == 0) &&
                    (scratch->edges[edge_index].start_y <= scratch->scan_y)) {
                    scratch->edges[edge_index].state = edge_active;
                }
            }

            scratch->min_x = 0x7FFF;
            scratch->max_x = -0x7FFF;
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch->edges[edge_index].state > 0) {
                    x = scratch->edges[edge_index].x;
                    scratch->edge_x = x;
                    if (x < scratch->min_x) {
                        scratch->min_x = x;
                    }
                    x = scratch->edge_x;
                    if (scratch->max_x < x) {
                        scratch->max_x = x;
                    }
                    edge_error = scratch->edges[edge_index].error + scratch->edges[edge_index].error_inc;
                    scratch->edges[edge_index].error = edge_error;
                    if (edge_error >= 0) {
                        do {
                            scratch->edges[edge_index].x += scratch->edges[edge_index].x_inc;
                            scratch->edges[edge_index].remaining_x -= 0x40;
                            scratch->edges[edge_index].error -= scratch->edges[edge_index].error_dec;
                        } while ((scratch->edges[edge_index].remaining_x > 0) &&
                                 (scratch->edges[edge_index].error >= 0));
                    }
                    x = scratch->edges[edge_index].x;
                    scratch->edge_x = x;
                    if (x < scratch->min_x) {
                        scratch->min_x = x;
                    }
                    x = scratch->edge_x;
                    if (scratch->max_x < x) {
                        scratch->max_x = x;
                    }
                }
            }

            scratch->min_x =
                (scratch->min_x - 0x20) & ~0x3F;
            scratch->max_x =
                (scratch->max_x + 0x20) & ~0x3F;
            min_x = scratch->min_x;
            if (min_x < 0) {
                min_x += 0x3F;
            }
            row = scratch->scan_y;
            scratch->cell_x = min_x >> 6;
            if (row < 0) {
                row += 0x3F;
            }
            row >>= 6;
            scratch->row_base = row;
            if (row < 0) {
                scratch->row_base = 0;
            } else {
                row_bound = scratch->row_mask;
                if (row >= row_bound) {
                    row_base = row_bound << scratch->x_shift;
                } else {
                    row_base = row << scratch->x_shift;
                }
                scratch->row_base = row_base;
            }

            edge_index = 3;
            if (scratch->min_x <= scratch->max_x) {
                do {
                    cell_x = scratch->cell_x;
                    if (cell_x < 0) {
                        cell_index = scratch->row_base;
                        cell_x &= 3;
                        cell_index += cell_x;
                        scratch->cell_index = cell_index;
                    } else {
                        col_bound = scratch->column_mask;
                        if (cell_x >= col_bound) {
                            cell_index = scratch->row_base;
                            cell_x &= 3;
                            cell_index += col_bound;
                            cell_index += cell_x;
                            cell_index -= 3;
                            scratch->cell_index = cell_index;
                        } else {
                            cell_index = scratch->row_base;
                            cell_index += cell_x;
                            scratch->cell_index = cell_index;
                        }
                    }
                    cell_id = cell_table[scratch->cell_index];
                    scratch->shade = cell_id;
                    if (cell_id == 0) {
                        vertex_x = scratch->min_x;
                        top_y = (u16) scratch->scan_y;
                        scratch->vertices[0].z = scratch->vertices[1].z = scratch->vertices[2].z =
                            scratch->vertices[3].z = 0;
                        bottom_y = top_y;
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
                        vertex_x += 0x40;
                        bottom_y += 0x40;
                        scratch->vertices[1].x = scratch->vertices[3].x = vertex_x;
                        scratch->vertices[2].y = scratch->vertices[3].y = bottom_y;
                        scratch->vertices[0].y = scratch->vertices[1].y = top_y;

                        gte_ldv3(vertices, &scratch->vertices[1], &scratch->vertices[2]);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&scratch->clip_area);
                        if (scratch->clip_area > 0) {
                            quad = (POLY_FT4 *)packet;
                            gte_stsxy3_g3(packet);
                            gte_stdp(&scratch->shade);
                            gte_avsz3();
                            gte_stotz(&scratch->depth);
                            gte_ldv0(&scratch->vertices[3]);
                            gte_rtps();
                            gte_stsxy(&quad->x3);
                            gte_stdp(&scratch->last_shade);
                            gte_stszotz(&scratch->last_depth);

                            tri_avg = scratch->depth;
                            last_value = scratch->last_depth;
                            twice_avg = tri_avg << 1;
                            scratch->depth =
                                (tri_avg + twice_avg + last_value + 3) >> 2;
                            if (scratch->depth >= GPU_ORDER_DEPTH_COUNT) {
                                scratch->depth = 0x1DF;
                            }
                            tri_avg = scratch->shade;
                            last_value = scratch->last_shade;
                            twice_avg = tri_avg << 1;
                            scratch->shade =
                                (tri_avg + twice_avg + last_value) >> 2;

                            gte_ldv0(&scratch->normal);
                            gte_ldrgb(scratch);
                            vertex_z = scratch->vertices[3].z;
                            vertex_z = (s16)vertex_z;
                            shade_factor = 0;
                            if (vertex_z > 0) {
                                shade_factor = vertex_z << 2;
                            }
                            gte_ldir0(shade_factor);
                            setlen(quad, GPU_POLY_FT4_LENGTH);
                            gte_ncds_b();
                            gte_strgb(&quad->r0);

                            uv_left = (u8)scratch->uv_scroll;
                            quad->u0 = quad->u2 = uv_left;
                            uv_right = (u8)scratch->uv_scroll + 0x3F;
                            quad->u1 = quad->u3 = uv_right;
                            uv_top = -(u8)scratch->uv_scroll;
                            red = quad->r0;
                            quad->v0 = quad->v1 = uv_top;
                            v_scroll = (u8)scratch->uv_scroll;
                            quad->tpage = 0x2D;
                            quad->clut = CLUT_ID(16, 471);
                            quad->r0 = red >> 1;
                            quad->g0 >>= 1;
                            uv_bottom = 0x3F - v_scroll;
                            quad->v2 = quad->v3 = uv_bottom;
                            quad->b0 >>= 1;
                            addPrim(scratch->chain_tag, packet);
                            packet += sizeof(POLY_FT4);
                            if (packet_limit < packet) {
                                goto done;
                            }
                        }
                    }
                    scratch->cell_x += 1;
                    scratch->min_x += 0x40;
                    if (scratch->max_x < scratch->min_x) {
                        break;
                    }
                } while (1);
            }

            edge_index = 3;
            edge_done = -1;
            scratch->scan_y += 0x40;
            while (edge_index >= 0) {
                if (scratch->edges[edge_index].state > 0) {
                    scratch->edges[edge_index].remaining -= 0x40;
                    if (scratch->edges[edge_index].remaining <= 0) {
                        scratch->edges[edge_index].state = edge_done;
                        scratch->edge_count -= 1;
                    }
                }
                edge_index--;
            }
            edge_index = 3;
        } while (scratch->edge_count != 0);
    }

done:
    draw_rect.words[1] = RECT_WORD(0x40, 0x40);
    draw_rect.words[0] = 0;
    SetDrawMode(packet, 0, 0, 0x20, &draw_rect.rect);
    AddPrim(scratch->chain_tag, packet);
    packet += sizeof(DR_MODE);
    state->draw_buffer->packetCursor = packet;
}
