#include "slus/map_state.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
/* Shaded tile rendering. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800AF9D8, PD:town/engine:800D1548. */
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

    uv->u2 = texture_u;
    uv->u0 = texture_u;
    right_u = texture_u + 0x1F;
    uv->v1 = texture_v;
    uv->v0 = texture_v;
    bottom_v = texture_v + 0x1F;
    uv->u3 = right_u;
    uv->u1 = right_u;
    uv->v3 = bottom_v;
    uv->v2 = bottom_v;
    uv->tpage = texture_page;
    uv->clut = palette;
}

/* Render visible town map tiles as shaded polygons in the ordering table. */
void render_shaded_map_tiles(void) {
    GameView *view_params;
    GameState *state_2;
    MapRuntimeState *scene_state_2;
    s32 width_shift;
    s32 tile_index;
    s32 height_shift;
    s32 max_column;
    s32 max_row;
    s32 flat_color;
    s32 base_color;
    void *ordering_table;
    u8 draw_mode;
    u32 draw_flags;
    s32 *depth_bucket;
    Vec8 *vertices;
    Vec8 *normals;
    s32 tile_id;
    s32 tile_flags;
    s32 next_x;
    s32 row_progress;
    s32 edge_x;
    s32 span_x;
    s32 edge_error;
    s32 stepped_x;
    s32 span_end_x;
    s32 row_index;
    s32 work_bits;
    s32 work_value;
    u16 half_y;
    s32 y_shift;
    s32 column_rounding;
    Vec8 *normal;
    s32 column_limit;
    s32 edge_index;
    u16 *tile_map;
    s32 row_rounding;
    u16 normal_index;
    LitMeshQuadPacket *packet;
    SVECTOR *view_bounds;
    MapGrid *map_data;
    const MapTilePacketCoords *tile_uvs;
    TownIndexedSurfaceCell *polygon;
    s32 x_step;
    u32 error_step;
    s32 row_limit;
    s32 fourth_depth;
    u32 packed_xy;
    u32 *work_ptr;
    u32 coord_offset;
    ScanEdge *edges;
    u16 *edge_count;
    GpuContext *render_buffer;
    u32 tag_low_mask;
    u32 tag_high_mask;
    s32 one;
    ScratchAddress scratch;
    register s32 *vertex_input;
    GameWork *render_state;

    render_state = &g_game_work;
    map_data = &render_state->map;
    tile_map = render_state->map.cells;
    vertices = map_data->vertices;
    normals = map_data->surface_planes;
    SetColorMatrix(&render_state->view.color_matrix);
    view_params = &render_state->view;
    SetFogFar(view_params->fog_far, view_params->projection_distance);
    scratch = (ScratchAddress){ (S_func_800AED64_4 *)0x1F800000 };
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
    base_color = ((s32)(render_state->view.tint.word));
    edge_count = (u16 *)(scratch.address | 0x174);
    scratch.ptr->base_color = base_color;
    ordering_table = render_state->draw_buffer;
    width_shift = map_data->shiftX;
    height_shift = map_data->shiftY;
    max_column = map_data->maskX;
    max_row = map_data->maskY;
    state_2 = GAME_STATE;
    flat_color = state_2->options.option_color;
    draw_mode = state_2->options.draw_mode;
    draw_flags = state_2->options.blend_enabled;
    ordering_table += 0xB0;
    scratch.ptr->x_shift = (s32) width_shift;
    (scratch.ptr)->draw_flags = draw_flags;
    scratch.ptr->ordering_table_address = ordering_table;
    scratch.ptr->y_shift = (s32) height_shift;
    scratch.ptr->step_x = 0x40 << scratch.ptr->x_shift;
    scratch.ptr->max_column = (s32) max_column;
    scratch.ptr->max_row = (s32) max_row;
    scratch.ptr->flat_color = flat_color;
    scratch.ptr->draw_mode = draw_mode;
    render_buffer = render_state->draw_buffer;
    scratch.ptr->step_y = 0x40 << scratch.ptr->y_shift;
    packet = render_buffer->packetCursor;
    scratch.ptr->last_normal = 0xFFFF;
    scratch.ptr->edge_count = 4;
    scratch.ptr->packet_limit = (u8 *) packet + 0xCCCC;
    scratch.ptr->scan_y = (s16) init_polygon_edges(view_bounds, edges, edge_count);
    if (scratch.ptr->edge_count != 0) {
        one = 1;
        vertex_input = &scratch.ptr->v[0].xy;
        tile_uvs = (const MapTilePacketCoords *)&map_tile_uvs;
        tag_low_mask = 0xFFFFFF;
        tag_high_mask = 0xFF000000;
        do {
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch.ptr->edges[edge_index].state == 0) {
                    work_bits = scratch.ptr->edges[edge_index].start_y;
                    work_value = scratch.ptr->scan_y;
                    work_value = work_value < work_bits;
                    if (!work_value) {
                        scratch.ptr->edges[edge_index].state = one;
                    }
                }
            }
            scratch.ptr->min_x = 0x7FFF;
            scratch.ptr->max_x = -0x7FFF;
            for (edge_index = 3; edge_index >= 0; edge_index--) {
                if (scratch.ptr->edges[edge_index].state > 0) {
                    edge_x = scratch.ptr->edges[edge_index].x;
                    scratch.ptr->edge_x = edge_x;
                    if (edge_x < scratch.ptr->min_x) {
                        scratch.ptr->min_x = edge_x;
                    }
                    span_x = scratch.ptr->edge_x;
                    if (scratch.ptr->max_x < span_x) {
                        scratch.ptr->max_x = span_x;
                    }
                    edge_error = scratch.ptr->edges[edge_index].error + scratch.ptr->edges[edge_index].error_inc;
                    scratch.ptr->edges[edge_index].error = edge_error;
                    if (edge_error >= 0) {
                        x_step = scratch.ptr->edges[edge_index].x_inc;
                        error_step = scratch.ptr->edges[edge_index].error_dec;
                        do {
                            work_value = scratch.ptr->edges[edge_index].x;
                            work_bits = scratch.ptr->edges[edge_index].height;
                            work_value += x_step;
                            scratch.ptr->edges[edge_index].x = work_value;
                            work_value = scratch.ptr->edges[edge_index].error;
                            work_bits -= 0x40;
                            scratch.ptr->edges[edge_index].height = work_bits;
                            work_value -= error_step;
                            scratch.ptr->edges[edge_index].error = work_value;
                        } while (work_bits > 0 && work_value >= 0);
                    }
                    stepped_x = scratch.ptr->edges[edge_index].x;
                    scratch.ptr->edge_x = stepped_x;
                    if (stepped_x < scratch.ptr->min_x) {
                        scratch.ptr->min_x = stepped_x;
                    }
                    span_end_x = scratch.ptr->edge_x;
                    if (scratch.ptr->max_x < span_end_x) {
                        scratch.ptr->max_x = span_end_x;
                    }
                }
            }
            scratch.ptr->min_x = (scratch.ptr->min_x - 0x20) & ~0x3F;
            scratch.ptr->max_x = (scratch.ptr->max_x + 0x20) & ~0x3F;
            column_rounding = scratch.ptr->min_x;
            if (column_rounding < 0) {
                column_rounding += 0x3F;
            }
            row_rounding = scratch.ptr->scan_y;
            scratch.ptr->cell_x = column_rounding >> 6;
            row_index = (row_rounding / 64);
            scratch.ptr->row_base = row_index;
            if (row_index < 0) {
                scratch.ptr->row_base = 0;
            } else {
                row_limit = scratch.ptr->max_row;
                if (row_index >= row_limit) {
                    work_value = row_limit << scratch.ptr->x_shift;
                } else {
                    work_value = row_index << scratch.ptr->x_shift;
                }
                scratch.ptr->row_base = work_value;
            }

            work_bits = scratch.ptr->min_x;
            work_value = scratch.ptr->max_x;
            work_value = work_value < work_bits;
            if (!work_value) {
                while (1) {
                    work_bits = scratch.ptr->cell_x;
                    if (work_bits < 0) {
                        work_value = scratch.ptr->row_base;
                        work_bits &= 3;
                        work_value += work_bits;
                        scratch.ptr->cell_index = work_value;
                    } else {
                        column_limit = scratch.ptr->max_column;
                        if (work_bits >= column_limit) {
                            work_value = scratch.ptr->row_base;
                            work_bits &= 3;
                            work_value += column_limit;
                            work_value += work_bits;
                            work_value -= 3;
                            scratch.ptr->cell_index = work_value;
                        } else {
                            work_value = scratch.ptr->row_base;
                            work_value += work_bits;
                            scratch.ptr->cell_index = work_value;
                        }
                    }
                    tile_id = tile_map[scratch.ptr->cell_index] & 0x3FFF;
                    scratch.ptr->tile_index = tile_id;
                    if (tile_id != 0) {
                        tile_flags = tile_map[scratch.ptr->cell_index] & 0xC000;
                        scratch.ptr->tile_flags = tile_flags;
                        if (tile_flags != 0) {
                            scratch.ptr->v[3].z = 0;
                            scratch.ptr->v[2].z = 0;
                            scratch.ptr->v[1].z = 0;
                            scratch.ptr->v[0].z = 0;
                            scratch.ptr->v[0].xy = (u16) scratch.ptr->min_x | (scratch.ptr->scan_y << 0x10);
                            scratch.ptr->v[1].xy = ((u16) (scratch.ptr->min_x + 0x40))
                                | (scratch.ptr->scan_y << 0x10);
                            scratch.ptr->v[2].xy = (u16) scratch.ptr->min_x | ((scratch.ptr->scan_y + 0x40) << 0x10);
                            scratch.ptr->v[3].xy = ((u16) (scratch.ptr->min_x + 0x40))
                                | ((scratch.ptr->scan_y + 0x40) << 0x10);
                            gte_ldv3(vertex_input, &scratch.ptr->v[1], &scratch.ptr->v[2]);
                            packet->color.word = 0x2C404040;
                            gte_rtpt_nn();
                            gte_avsz3();
                            gte_stotz(&scratch.ptr->depth);
                            gte_stsxy3_g3(packet);
                            gte_ldv0(&scratch.ptr->v[3]);
                            packet->uv_clut.word = (s32) ((s32 *)&map_tile_uvs)[0];
                            gte_rtps_nn();
                            gte_stsxy(&packet->xy3);
                            packet->uv_page.word = tile_uvs->uv1_tpage;
                            packet->uv2 = tile_uvs->uv2;
                            packet->uv3 = tile_uvs->uv3;
                            gte_stszotz(&scratch.ptr->fourth_depth);
                            fourth_depth = scratch.ptr->fourth_depth;
                            work_value = scratch.ptr->depth;
                            work_bits = work_value << 1;
                            work_value += work_bits;
                            work_value += fourth_depth;
                            work_value += 3;
                            work_value >>= 2;
                            work_value += 4;
                            scratch.ptr->depth = work_value;
                            if ((u32)work_value >= 0x200U) {
                                scratch.ptr->depth = 0x1FF;
                            }
                            setlen(packet, 9);
                            packet->tag = (s32) ((packet->tag & tag_high_mask)
                                | (((u32 *)scratch.ptr->ordering_table_address)[scratch.ptr->depth] & tag_low_mask));
                            depth_bucket = (scratch.ptr->depth * 4) + scratch.ptr->ordering_table_address;
                            *depth_bucket = (*depth_bucket & tag_high_mask) | ((s32) packet & tag_low_mask);
                            packet++;
                        }
                        tile_index = scratch.ptr->tile_index;

                        scratch.ptr->face_height = 0;
                        polygon = map_data->cell_faces[tile_index];
                        for (;;) {
                            if (polygon->uv1_tpage != 0) {
                                /* BYTES: Combining the plane and UV halves changes the load (P20-199a, P20-199b). */
                                work_value = *(s32 *)&polygon->plane;
                                packed_xy = (u16) scratch.ptr->min_x;
                                /* BYTES: Copy the packed face words before their UV and flag fields are read. */
                                *(s32 *)&scratch.ptr->face_normal = work_value;
                                work_value = polygon->v0;
                                /* BYTES: Combining the UV and flag halves changes the load (P20-200a, P20-200b). */
                                work_bits = *(s32 *)&polygon->uv3;
                                /* BYTES: Splitting the UV and traversal fields changes the store (P20-201a, P20-201b). */
                                *(s32 *)&scratch.ptr->face_uv3 = work_bits;
                                work_value = vertices[work_value].xy;
                                work_bits = (u16)scratch.ptr->face_height;
                                /* BYTES: Transfer both vertex halves together before adjusting each coordinate. */
                                *(s32 *)&scratch.ptr->face_vertex_x = work_value;
                                work_value = polygon->v0;
                                coord_offset = scratch.ptr->face_vertex_x;
                                work_value <<= 3;
                                work_value += (s32)vertices;
                                packed_xy += coord_offset;
                                work_value = (u16)((Vec8 *)work_value)->z;
                                packed_xy &= 0xFFFF;
                                work_value -= work_bits;
                                scratch.ptr->v[0].z = work_value;
                                work_value = scratch.ptr->face_vertex_y;
                                work_bits = scratch.ptr->scan_y;
                                y_shift = work_value << 0x10;
                                work_value = polygon->v2;
                                y_shift >>= 0x10;
                                work_bits += y_shift;
                                work_bits <<= 0x10;
                                packed_xy |= work_bits;
                                scratch.ptr->v[0].xy = packed_xy;
                                packed_xy = (u16) scratch.ptr->min_x;
                                work_bits = (u16)scratch.ptr->face_height;
                                work_value = vertices[work_value].xy;
                                /* BYTES: Separate X and Y stores change the vertex transfer (P20-202a, P20-202b). */
                                *(s32 *)&scratch.ptr->face_vertex_x = work_value;
                                work_value = polygon->v2;
                                coord_offset = scratch.ptr->face_vertex_x;
                                work_value <<= 3;
                                work_value += (s32)vertices;
                                packed_xy += coord_offset;
                                work_value = (u16)((Vec8 *)work_value)->z;
                                packed_xy &= 0xFFFF;
                                work_value -= work_bits;
                                scratch.ptr->v[1].z = work_value;
                                work_value = scratch.ptr->face_vertex_y;
                                work_bits = scratch.ptr->scan_y;
                                y_shift = work_value << 0x10;
                                work_value = polygon->v4;
                                y_shift >>= 0x10;
                                work_bits += y_shift;
                                work_bits <<= 0x10;
                                packed_xy |= work_bits;
                                scratch.ptr->v[1].xy = packed_xy;
                                packed_xy = (u16) scratch.ptr->min_x;
                                work_value = vertices[work_value].xy;
                                /* BYTES: Separate X and Y stores change the vertex transfer (P20-203a, P20-203b). */
                                *(s32 *)&scratch.ptr->face_vertex_x = work_value;
                                work_value = scratch.ptr->face_vertex_x;
                                half_y = ((volatile S_func_800AED64_4 *)(scratch.ptr))->face_vertex_y;
                                work_bits = half_y;
                                packed_xy += work_value;
                                packed_xy &= 0xFFFF;
                                work_bits <<= 0x10;
                                work_value = scratch.ptr->scan_y;
                                work_bits >>= 0x10;
                                work_value += work_bits;
                                work_value <<= 0x10;
                                packed_xy |= work_value;
                                scratch.ptr->v[2].xy = packed_xy;
                                work_value = polygon->v4;
                                work_bits = (u16)vertices[work_value].z;
                                work_value = (u16)scratch.ptr->face_height;
                                work_bits -= work_value;
                                scratch.ptr->v[2].z = work_bits;
                                gte_ldv3(vertex_input, &scratch.ptr->v[1], &scratch.ptr->v[2]);
                                gte_rtpt();
                                gte_nclip();
                                gte_stopz(&scratch.ptr->clip_area);
                                if (scratch.ptr->clip_area >= 0) {
                                    work_value = polygon->v6;
                                    work_bits = (u16)vertices[work_value].z;
                                    work_value = (u16)scratch.ptr->face_height;
                                    work_bits -= work_value;
                                    scratch.ptr->v[3].z = work_bits;
                                    gte_stsxy3_g3(packet);
                                    gte_avsz3();
                                    gte_stotz(&scratch.ptr->depth);
                                    normal_index = scratch.ptr->face_normal;
                                    if (scratch.ptr->last_normal != normal_index) {
                                        scratch.ptr->last_normal = (s32) normal_index;
                                        gte_ldrgb(scratch.ptr);
                                        gte_ldv0(&normals[normal_index]);
                                        gte_nccs();
                                        gte_strgb(&scratch.ptr->lit_color);
                                    }
                                    work_value = polygon->v6;
                                    packed_xy = (u16) scratch.ptr->min_x;
                                    work_value = vertices[work_value].xy;
                                    /* BYTES: Separate X and Y stores change the vertex transfer (P20-204a, P20-204b). */
                                    *(s32 *)&scratch.ptr->face_vertex_x = work_value;
                                    work_value = scratch.ptr->face_vertex_x;
                                    half_y = ((volatile S_func_800AED64_4 *)(scratch.ptr))->face_vertex_y;
                                    work_bits = half_y;
                                    packed_xy += work_value;
                                    packed_xy &= 0xFFFF;
                                    work_bits <<= 0x10;
                                    work_value = scratch.ptr->scan_y;
                                    work_bits >>= 0x10;
                                    work_value += work_bits;
                                    work_value <<= 0x10;
                                    packed_xy |= work_value;
                                    scratch.ptr->v[3].xy = packed_xy;
                                    gte_ldv0(&scratch.ptr->v[3]);
                                    packet->uv_clut.word = polygon->uv0_clut;
                                    gte_rtps_nn();
                                    packet->uv_page.word = polygon->uv1_tpage;
                                    packet->uv2 = scratch.ptr->face_uv2;
                                    packet->uv3 =
                                        scratch.ptr->face_uv3;
                                    gte_stsxy(&packet->xy3);
                                    gte_stszotz(&scratch.ptr->fourth_depth);
                                    fourth_depth = scratch.ptr->fourth_depth;
                                    work_value = scratch.ptr->depth;
                                    work_bits = work_value << 1;
                                    work_value += work_bits;
                                    work_value += fourth_depth;
                                    work_value += 3;
                                    work_value >>= 2;
                                    scratch.ptr->depth = work_value;
                                    if ((u32) work_value >= 0x200U) {
                                        scratch.ptr->depth = 0x1FF;
                                    }
                                    if ((((s32) scratch.ptr->depth < 0x1C1) || ((s32) (scratch.ptr->v[0].z << 0x10) >= 0)
                                        || ((work_value = scratch.ptr->last_normal, work_value <<= 3,
                                        /* Preserve the index-first address add emitted for the normal lookup. */
                                        normal = (void *)(work_value + (unsigned long)normals),
                                        (normal->z < 0))
                                        && !(normal->xy & 0x0FFF0FFF)))
                                        && ((u32) scratch.ptr->depth < 0x200U)) {
                                        setlen(packet, 9);
                                        packet->color.word =
                                            (s32) scratch.ptr->lit_color;
                                        if (scratch.ptr->face_flags & 1) {
                                            packet->color.c.code |= 2;
                                        } else {
                                            work_value = 0xC000;
                                            work_bits = scratch.ptr->tile_flags;
                                            work_bits &= 0xC000;
                                            if (work_bits == work_value) {
                                                work_value = packet->xy1;
                                                work_bits = packet->xy2;
                                                packed_xy = packet->xy3;
                                                packet->uv_clut.word = work_value;
                                                packet->xy1 = work_bits;
                                                packet->uv_page.word = packed_xy;
                                                work_bits = scratch.ptr->flat_color;
                                                work_value = 5;
                                                setlen(packet, work_value);
                                                packet->color.word =
                                                    work_bits;
                                                work_value = scratch.ptr->depth;
                                                work_bits = scratch.ptr->ordering_table_address;
                                                work_value <<= 2;
                                                work_value += work_bits;
                                                work_bits = packet->tag;
                                                work_value = *(u32 *)work_value;
                                                work_bits &= tag_high_mask;
                                                work_value &= tag_low_mask;
                                                work_bits |= work_value;
                                                packet->tag = work_bits;
                                                work_ptr = (void *)scratch.ptr->depth;
                                                work_ptr = (void *)((s32)work_ptr * 4);
                                                work_value = scratch.ptr->ordering_table_address;
                                                work_ptr = (void *)((unsigned long)work_ptr + work_value);
                                                work_value = (s32) packet & tag_low_mask;
                                                work_bits = *work_ptr;
                                                packet++;
                                                work_bits &= tag_high_mask;
                                                work_bits |= work_value;
                                                *work_ptr = work_bits;
                                                setlen(packet, one);
                                                work_bits = scratch.ptr->draw_mode;
                                                work_value = 0xE1000000;
                                                work_bits &= 0x9FF;
                                                work_bits |= work_value;
                                                packet->color.word =
                                                    work_bits;
                                            }
                                        }

                                        work_value = scratch.ptr->depth;
                                        work_bits = scratch.ptr->ordering_table_address;
                                        work_value <<= 2;
                                        work_value += work_bits;
                                        work_bits = packet->tag;
                                        work_value = *(u32 *)work_value;
                                        work_bits &= tag_high_mask;
                                        work_value &= tag_low_mask;
                                        work_bits |= work_value;
                                        packet->tag = work_bits;
                                        work_ptr = (void *)scratch.ptr->depth;
                                        work_ptr = (void *)((s32)work_ptr * 4);
                                        work_value = scratch.ptr->ordering_table_address;
                                        work_ptr = (void *)((unsigned long)work_ptr + work_value);
                                        work_bits = *work_ptr;
                                        work_value = (s32) packet & tag_low_mask;
                                        packet++;
                                        work_bits &= tag_high_mask;
                                        work_bits |= work_value;
                                        *work_ptr = work_bits;
                                        work_bits = scratch.ptr->face_skip;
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
                                if (normals[scratch.ptr->face_normal].z < 0) {
                                    if (scratch.ptr->face_skip != one
                                        || (s32) scratch.ptr->face_flags << 0x18 >= 0) {
                                        polygon++;
                                        continue;
                                    }
                                    break;
                                }
                                work_bits = scratch.ptr->face_skip;
                                if ((work_bits & 0xF0) || (s32) scratch.ptr->face_flags << 0x18 >= 0) {
                                    work_bits &= 0xF;
                                    polygon += work_bits;
                                    continue;
                                }
                                break;
                            }
                            /* BYTES: A halfword test changes the signed flag check (P20-206a, P20-206b). */
                            if ((u8)polygon->flags != one || ((s8 *)&polygon->flags)[1] >= 0) {
                                polygon++;
                                continue;
                            }
                            break;
                        }
                        if (scratch.ptr->packet_limit < (u8 *)packet) {
                            MapRuntimeState *scene_state;

                            render_state->draw_buffer->packetCursor = packet;
                            scene_state = &map_runtime_state;
                            if ((scene_state->scene_selector == 0xC) && ((u32) ((u16)scene_state->map_index - 0x25) >= 5U)
                                && (scene_state->map_index != 0x34)) {
                                draw_empty_map_cell_quads(scratch.ptr->packet_limit);
                            }
                            return;
                        }
                    }
                    scratch.ptr->cell_x += 1;
                    next_x = scratch.ptr->min_x + 0x40;
                    scratch.ptr->min_x = next_x;
                    if (scratch.ptr->max_x < next_x) {
                        break;
                    }
                }
            }
            row_progress = scratch.ptr->scan_y;
            row_progress += 0x40;
            scratch.ptr->scan_y = row_progress;
            for (edge_index = 3, column_rounding = -1; edge_index >= 0; edge_index--) {
                if (scratch.ptr->edges[edge_index].state > 0) {
                    row_progress = scratch.ptr->edges[edge_index].remaining - 0x40;
                    scratch.ptr->edges[edge_index].remaining = row_progress;
                    if (row_progress <= 0) {
                        scratch.ptr->edges[edge_index].state = column_rounding;
                        scratch.ptr->edge_count = scratch.ptr->edge_count - 1;
                    }
                }
            }
        } while (scratch.ptr->edge_count != 0);
    }
    render_state->draw_buffer->packetCursor = packet;
    scene_state_2 = &map_runtime_state;
    if ((scene_state_2->scene_selector == 0xC) && ((u32) ((u16)scene_state_2->map_index - 0x25) >= 5U)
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
    u32 addr_mask;
    u32 length_mask;
    s32 edge_active;
    DungeonVertex *vertices;
    s32 initial_size;
    s32 draw_rect[2];
    s32 x_shift;
    s32 y_shift;
    s32 map_height;
    s32 bound_x;
    s32 bound_y;
    s32 edge_index;
    s32 cell_x;
    s32 uv_bottom;
    s32 packet_addr;
    s32 min_x;
    s32 x;
    s32 row;
    s32 row_bound;
    s32 row_base;
    s32 col_bound;
    s32 edge_error;
    s32 shade_factor;
    s32 x_step;
    s32 error_step;
    MapEdgeCursor *edge_row;
    s32 cell_index;
    s32 tri_avg;
    s32 twice_avg;
    s32 last_value;
    u16 bottom_y;
    s32 rows_left;
    s32 uv_scroll;
    s32 uv_left;
    s32 uv_right;
    s32 uv_top;
    s32 v_scroll;
    s32 next_x;
    u32 red;
    SVECTOR *clip_vertices;
    s32 vertex_z;
    s32 top_y;
    s32 coord_copy;
    u16 cell_id;
    u16 vertex_x;
    s32 *packet;
    POLY_FT4 *quad;
    s32 edge_done;
    u32 *chain_addr;
    s32 packet_tag;
    s32 chain_tag;

    scratch = (MapQuadScratch *)0x1F800000;

    scratch->normal.vz = -0x1000;

    state = &g_game_work;
    map_bounds = &state->map;
    scratch->normal.vx = 0;
    scratch->normal.vy = 0;
    render_state = g_game_work.draw_buffer;
    x_shift = map_bounds->shiftX;
    initial_size = 0x01000100;
    y_shift = map_bounds->shiftY;
    chain_addr = &render_state->orderTag[527];
    scratch->chain_tag = chain_addr;
    scratch->y_shift = y_shift;
    scratch->x_shift = x_shift;
    scratch->step_x = 0x40 << x_shift;
    bound_x = map_bounds->maskX;
    bound_y = map_bounds->maskY;
    uv_scroll = (state->frame_counter >> 1) & 0x3F;
    map_height = 0x40 << y_shift;
    scratch->step_y = map_height;
    scratch->map_width = bound_x;
    scratch->map_height = bound_y;
    scratch->uv_scroll = uv_scroll;

    packet = render_state->packetCursor;
    scratch->color = state->view.tint.word;
    draw_rect[0] = 0;
    draw_rect[1] = initial_size;
    cell_table = state->map.cells;
    SetDrawMode(packet, 0, 0, 0x20, draw_rect);
    AddPrim(scratch->chain_tag, packet);
    packet += 3;
    scratch->edge_count = 4;
    clip_vertices = g_game_work.view.outline;
    scratch->scan_y =
        (s16)init_polygon_edges(clip_vertices,
                      scratch->edges,
                      &scratch->edge_count);

    if (scratch->edge_count != 0) {
        edge_active = 1;
        vertices = scratch->vertices;
        addr_mask = 0x00FFFFFF;
        length_mask = 0xFF000000;
        do {
            edge_index = 3;
            do {
                if ((scratch->edges[edge_index].state == 0) &&
                    (scratch->edges[edge_index].start_y <= scratch->scan_y)) {
                    scratch->edges[edge_index].state = edge_active;
                }
                edge_index--;
            } while (edge_index >= 0);

            edge_index = 3;
            scratch->min_x = 0x7FFF;
            scratch->max_x = -0x7FFF;
            do {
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

                        edge_row = (MapEdgeCursor *)((u8 *)scratch + edge_index * sizeof(ScanEdge));
                        x_step = edge_row->edge.x_inc;
                        error_step = edge_row->edge.error_dec;
                        do {
                            edge_row->edge.x += x_step;
                            edge_row->edge.height -= 0x40;
                            edge_row->edge.error -= error_step;
                        } while ((edge_row->edge.height > 0) &&
                                 (edge_row->edge.error >= 0));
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
                edge_index--;
            } while (edge_index >= 0);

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
                row_bound = scratch->map_height;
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
                        col_bound = scratch->map_width;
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
                        scratch->vertices[3].z = 0;
                        scratch->vertices[2].z = 0;
                        scratch->vertices[1].z = 0;
                        scratch->vertices[0].z = 0;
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
                        scratch->vertices[2].x = vertex_x;
                        scratch->vertices[0].x = vertex_x;
                        vertex_x += 0x40;
                        bottom_y += 0x40;
                        scratch->vertices[3].x = vertex_x;
                        scratch->vertices[1].x = vertex_x;
                        scratch->vertices[3].y = bottom_y;
                        scratch->vertices[2].y = bottom_y;
                        scratch->vertices[1].y = top_y;
                        scratch->vertices[0].y = top_y;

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
                            if ((u32)scratch->depth >= 0x1E0U) {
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
                            setlen(quad, 9);
                            gte_ncds_nn();
                            gte_strgb(&quad->r0);

                            uv_left = (u8)scratch->uv_scroll;
                            quad->u2 = uv_left;
                            quad->u0 = uv_left;
                            uv_right = (u8)scratch->uv_scroll + 0x3F;
                            quad->u3 = uv_right;
                            quad->u1 = uv_right;
                            uv_top = -(s32)(u8)scratch->uv_scroll;
                            red = quad->r0;
                            quad->v1 = uv_top;
                            quad->v0 = uv_top;
                            v_scroll = (u8)scratch->uv_scroll;
                            quad->tpage = 0x2D;
                            quad->clut = 0x75C1;
                            quad->r0 = red >> 1;
                            quad->g0 >>= 1;
                            uv_bottom = 0x3F - v_scroll;
                            quad->v3 = uv_bottom;
                            quad->v2 = uv_bottom;
                            quad->b0 >>= 1;
                            chain_tag = *scratch->chain_tag;
                            packet_tag = *packet;
                            *packet =
                                (packet_tag & length_mask) |
                                (chain_tag & addr_mask);
                            packet_addr = (s32)packet & addr_mask;
                            packet += 10;
                            *scratch->chain_tag =
                                (*scratch->chain_tag & length_mask) |
                                packet_addr;
                            if (packet_limit < (u8 *)packet) {
                                goto done;
                            }
                        }
                    }
                    scratch->cell_x += 1;
                    next_x = scratch->min_x + 0x40;
                    scratch->min_x = next_x;
                    if (scratch->max_x < next_x) {
                        break;
                    }
                } while (1);
            }

            edge_index = 3;
            edge_done = -1;
            scratch->scan_y += 0x40;
            do {
                if (scratch->edges[edge_index].state > 0) {
                    rows_left = scratch->edges[edge_index].remaining - 0x40;
                    scratch->edges[edge_index].remaining = rows_left;
                    if (rows_left <= 0) {
                        scratch->edges[edge_index].state = edge_done;
                        scratch->edge_count -= 1;
                    }
                }
                edge_index--;
            } while (edge_index >= 0);
            edge_index = 3;
        } while (scratch->edge_count != 0);
    }

done:
    draw_rect[1] = 0x400040;
    draw_rect[0] = 0;
    SetDrawMode(packet, 0, 0, 0x20, draw_rect);
    AddPrim(scratch->chain_tag, packet);
    packet += 3;
    state->draw_buffer->packetCursor = packet;
    return;
}
