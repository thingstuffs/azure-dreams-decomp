/* Processes circular segments and projects depth strips and quads. */
#include "shared/gpu_packets.h"
#include "dungeon/actor/depth_strip_projection_g00337.h"
#include "dungeon/actor.h"

/* Processes circular segments in both directions and saves the last successful result. */
s32 process_circular_segments(ObjectPhaseBody *shape, ObjectPosition *unused, SpriteFrameState *segment) {
    u8 *last_result = 0;
    u8 *cursor;
    s32 result;
    s16 angle;
    s16 next_angle;
    s16 angle_step;
    s16 start_x;
    s32 end_y;
    s16 coord;
    DepthStripScratch *scratch = (DepthStripScratch *)0x1F800000;
    GameWork *gw = &g_game_work;
    GpuContext *state;
    s16 start_angle;
    SpritePartCommand *segment_data;
    s32 rotation;
    u16 flags;
    s32 segment_byte;
    s32 offset_x;
    s32 offset_y;

    state = gw->draw_buffer;
    last_result = state->packetCursor;
    scratch->order_tags = &state->orderTag[528];
    segment_data = segment->source;
    scratch->parts = segment_data;
    offset_x = ((u16)gw->view.view_offset.parts.view_offset_x);
    offset_y = ((u16)gw->view.view_offset.parts.view_offset_y);
    segment_byte = segment_data->code;
    flags = segment->flags;
    segment->color.c.code = segment_byte;
    if (flags & 8) {
        if (flags & 4) {
            segment->color.c.code = segment_byte | 2;
        } else {
            segment->color.c.code = segment_byte & 0xfd;
        }
    }

    angle = (u8)shape->offset;
    rotation = ((u16)gw->view.camera_rotation.parts.viewAngle);
    angle += 0xc00;
    angle -= (rotation + 0x80) & 0xf00;
    angle_step = angle;
    start_angle = angle;

    {
        s32 raw_x;
        s32 raw_y;
        s32 scaled_coord;
        s32 end_x;
        start_x = rcos(angle) * 6 - offset_x;
        scaled_coord = rsin(angle) * 6;
        coord = scaled_coord - offset_y;
        for (;;) {
            next_angle = angle_step;
            next_angle += 0x80;
            angle = next_angle;
            scratch->vertices[2].vx = start_x;
            scratch->vertices[0].vx = start_x;
            scratch->vertices[2].vy = coord;
            scratch->vertices[0].vy = coord;
            raw_x = rcos(angle);
            coord = (raw_x * 6) - offset_x;
            raw_y = rsin(angle);
            end_y = (raw_y * 6) - offset_y;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            scratch->vertices[3].vy = end_y;
            scratch->vertices[1].vy = end_y;
            cursor = project_depth_strips_and_quads(shape, segment, scratch, last_result, 0);
            next_angle += 0x80;
            if (cursor == 0)
                break;
            last_result = cursor;
            angle_step = next_angle;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            scratch->vertices[2].vy = end_y;
            scratch->vertices[0].vy = end_y;
            end_x = rcos(next_angle) * 6 - offset_x;
            start_x = end_x;
            scaled_coord = rsin(next_angle) * 6 - offset_y;
            coord = scaled_coord;
            scratch->vertices[3].vx = end_x;
            scratch->vertices[1].vx = end_x;
            scratch->vertices[3].vy = scaled_coord;
            scratch->vertices[1].vy = scaled_coord;
            cursor = project_depth_strips_and_quads(shape, segment, scratch, last_result, 1);
            if (cursor == 0)
                break;
            last_result = cursor;
        }
    }

    {
        s32 raw_x;
        s32 raw_y;
        u8 *call_previous;
        s32 scaled_coord;
        s32 end_x;
        angle = start_angle;
        start_x = rcos(angle) * 6 - offset_x;
        coord = rsin(angle) * 6 - offset_y;

        for (;;) {
            s32 segment_end_y;
            next_angle = start_angle;
            next_angle -= 0x80;
            angle = next_angle;
            scratch->vertices[3].vx = start_x;
            scratch->vertices[1].vx = start_x;
            scratch->vertices[3].vy = coord;
            scratch->vertices[1].vy = coord;
            raw_x = rcos(angle);
            coord = raw_x * 6 - offset_x;
            raw_y = rsin(angle);
            call_previous = last_result;
            scaled_coord = raw_y * 6;
            segment_end_y = scaled_coord - offset_y;
            scratch->vertices[2].vx = coord;
            scratch->vertices[0].vx = coord;
            scratch->vertices[2].vy = segment_end_y;
            scratch->vertices[0].vy = segment_end_y;
            cursor = project_depth_strips_and_quads(shape, segment, scratch, call_previous, 1);
            next_angle -= 0x80;
            if (cursor == 0)
                break;
            last_result = cursor;
            start_angle = next_angle;
            scratch->vertices[3].vx = coord;
            scratch->vertices[1].vx = coord;
            scratch->vertices[3].vy = segment_end_y;
            scratch->vertices[1].vy = segment_end_y;
            end_x = rcos(next_angle) * 6 - offset_x;
            start_x = end_x;
            scaled_coord = rsin(next_angle) * 6 - offset_y;
            coord = scaled_coord;
            call_previous = last_result;
            scratch->vertices[2].vx = end_x;
            scratch->vertices[0].vx = end_x;
            scratch->vertices[2].vy = scaled_coord;
            scratch->vertices[0].vy = scaled_coord;
            next_angle = 0;
            cursor = project_depth_strips_and_quads(shape, segment, scratch, call_previous, next_angle);
            if (cursor == 0)
                break;
            last_result = cursor;
        }
    }
    {
        GpuContext *final_state;
        final_state = gw->draw_buffer;
        result = 0;
        final_state->packetCursor = last_result;
    }
    return result;
}

/* Projects depth strips and queues visible textured quad pairs with distance shading. */
u8 *project_depth_strips_and_quads(ObjectPhaseBody *origin, SpriteFrameState *unused, DepthStripScratch *scratch, u8 *packet_buffer, s16 texture_arg) {
    s32 depth_step;
    u32 cached_v;
    s32 shade_uv;
    s32 shade_uv_2;
    s32 info_byte;
    s32 shade_u;
    s32 clamp_vertex;
    s32 texture_height;
    s32 coord_bits;
    s32 vertex_value;
    s32 entry_v;
    s32 x_in_bounds;
    s32 near_mid_x;
    s32 texture_right;
    s32 far_mid_x;
    s32 near_mid_y;
    s32 far_mid_y;
    s32 visible_left;
    s32 visible_near;
    s32 visible_strips;
    SpritePartCommand *texture_entry;
    s32 quad_index;
    s32 strip_index;
    s32 visible_right;
    u16 screen_y;
    u16 texture_index;
    u16 shade_offset;

    (void)unused;
    visible_strips = 0;
    texture_index = texture_arg;
    shade_offset = (s16)origin->phase >= 0xE00;
    entry_v = origin->phase;
    coord_bits = entry_v - 0x6200;
    vertex_value = entry_v - 0x5400;
    scratch->vertices[1].vz = coord_bits;
    scratch->vertices[0].vz = coord_bits;
    scratch->vertices[3].vz = vertex_value;
    scratch->vertices[2].vz = vertex_value;
    for (strip_index = 0; strip_index < 0xE; strip_index++) {
        scratch->vertices[0].vz += 0xE00;
        scratch->vertices[1].vz += 0xE00;
        scratch->vertices[2].vz += 0xE00;
        scratch->vertices[3].vz += 0xE00;
        if (func_80065610(&scratch->vertices[0], &scratch->vertices[1],
                &scratch->vertices[2], &scratch->vertices[3],
                &scratch->screen[0], &scratch->screen[1],
                &scratch->screen[2], &scratch->screen[3],
                &scratch->depth_step, &scratch->projection_C0,
                &scratch->projection_94) > 0) {
            visible_near = 0;
            if ((u32)(((u16)scratch->screen[0].vx + 0x20) & 0xFFFF) < 0x181U) {
                screen_y = (u16)scratch->screen[0].vy + 0x20;
                visible_near = screen_y < 0x121U;
            }
            visible_right = 0;
            if ((u32)(((u16)scratch->screen[1].vx + 0x20) & 0xFFFF) < 0x181U) {
                screen_y = (u16)scratch->screen[1].vy + 0x20;
                visible_right = screen_y < 0x121U;
            }
            visible_left = 0;
            x_in_bounds = (u32)(((u16)scratch->screen[2].vx + 0x20) & 0xFFFF) < 0x181U;
            visible_near |= visible_right;
            if (x_in_bounds) {
                screen_y = (u16)scratch->screen[2].vy + 0x20;
                visible_left = screen_y < 0x121U;
            }
            visible_right = 0;
            x_in_bounds = (u32)(((u16)scratch->screen[3].vx + 0x20) & 0xFFFF) < 0x181U;
            shade_uv_2 = visible_near | visible_left;
            visible_left = shade_uv_2;
            if (x_in_bounds) {
                screen_y = (u16)scratch->screen[3].vy + 0x20;
                visible_right = screen_y < 0x121U;
            }
            if ((visible_left | visible_right) != 0) {
                {
                    StripPacket *geometry_view = (StripPacket *)packet_buffer;
                    geometry_view->near_quad.unk_04 = *(s32 *)&scratch->screen[0];
                    geometry_view->near_quad.unk_1C = *(s32 *)&scratch->screen[2];
                    geometry_view->near_quad.unk_44 = *(s32 *)&scratch->screen[1];
                    geometry_view->far_quad.unk_10 = *(s32 *)&scratch->screen[3];
                    near_mid_x = (scratch->screen[0].vx
                        + scratch->screen[1].vx) >> 1;
                    geometry_view->near_quad.unk_38 = near_mid_x;
                    geometry_view->near_quad.unk_10 = near_mid_x;
                    far_mid_x = (scratch->screen[2].vx
                        + scratch->screen[3].vx) >> 1;
                    geometry_view->far_quad.unk_04 = far_mid_x;
                    geometry_view->near_quad.unk_28 = far_mid_x;
                    near_mid_y = (scratch->screen[0].vy
                        + scratch->screen[1].vy) >> 1;
                    geometry_view->near_quad.unk_3A = near_mid_y;
                    geometry_view->near_quad.unk_12 = near_mid_y;
                    far_mid_y = (scratch->screen[2].vy
                        + scratch->screen[3].vy) >> 1;
                    geometry_view->far_quad.unk_06 = far_mid_y;
                    geometry_view->near_quad.unk_2A = far_mid_y;
                }
                depth_step = (s16)scratch->vertices[0].vz % 3584;
                scratch->depth_step = depth_step;
                if (depth_step < 0) {
                    depth_step += 0xFF;
                }
                depth_step >>= 8;
                scratch->depth_step = depth_step;
                screen_y = shade_offset;
                if (screen_y != 0) {
                    scratch->depth_step = depth_step + 0x10;
                }
                shade_uv = 0x80;
                vertex_value = (u16) scratch->depth_step;
                coord_bits = strip_index << 4;
                vertex_value += coord_bits;
                shade_u = 0xE0 - vertex_value;
                texture_height = (s16)shade_u;
                clamp_vertex = shade_u;
                if (texture_height < 0x81) {
                    shade_uv = shade_u;
                    if (texture_height < 0) {
                        shade_uv = 0;
                    }
                }
                coord_bits = clamp_vertex - 0x10;
                clamp_vertex = coord_bits;
                coord_bits <<= 0x10;
                {
                    StripPacket *shade_view = (StripPacket *)packet_buffer;
                    shade_view->near_quad.unk_02 = shade_uv;
                    shade_view->near_quad.unk_0E = shade_uv;
                    shade_view->near_quad.unk_42 = shade_uv;
                    shade_view->near_quad.unk_36 = shade_uv;
                    shade_view->near_quad.unk_01 = shade_uv;
                    shade_view->near_quad.unk_0D = shade_uv;
                    shade_view->near_quad.unk_41 = shade_uv;
                    shade_view->near_quad.unk_35 = shade_uv;
                    shade_view->near_quad.unk_00 = shade_uv;
                    shade_view->near_quad.unk_0C = shade_uv;
                    shade_view->near_quad.unk_40 = shade_uv;
                    shade_view->near_quad.unk_34 = shade_uv;
                }
                shade_uv = coord_bits >> 0x10;
                if (shade_uv >= 0x81) {
                    clamp_vertex = 0x80;
                } else {
                    if (shade_uv < 0) {
                        clamp_vertex = 0;
                    }
                }
                quad_index = 0;
                {
                    StripPacket *clamp_view = (StripPacket *)packet_buffer;
                    clamp_view->near_quad.unk_1A = clamp_vertex;
                    clamp_view->near_quad.unk_26 = clamp_vertex;
                    clamp_view->far_quad.unk_0E = clamp_vertex;
                    clamp_view->far_quad.unk_02 = clamp_vertex;
                    clamp_view->near_quad.unk_19 = clamp_vertex;
                    clamp_view->near_quad.unk_25 = clamp_vertex;
                    clamp_view->far_quad.unk_0D = clamp_vertex;
                    clamp_view->far_quad.unk_01 = clamp_vertex;
                    clamp_view->near_quad.unk_18 = clamp_vertex;
                    clamp_view->near_quad.unk_24 = clamp_vertex;
                    clamp_view->far_quad.unk_0C = clamp_vertex;
                    clamp_view->far_quad.unk_00 = clamp_vertex;
                }
                texture_entry = scratch->parts + (((strip_index & 1) << 1) + ((s16)texture_index << 2));
                do {
                    StripQuad *quad_view = (StripQuad *)packet_buffer;
                    SetPolyGT4(packet_buffer);
                    info_byte = texture_entry->data.texture.u0;
                    scratch->texture_u = info_byte;
                    info_byte = texture_entry->data.texture.v0;
                    scratch->texture_v = info_byte;
                    shade_u = scratch->texture_u;
                    info_byte = texture_entry->data.texture.width;
                    scratch->right = info_byte;
                    cached_v = scratch->texture_v;
                    shade_uv = cached_v;
                    info_byte = texture_entry->data.texture.height;
                    scratch->bottom = info_byte;
                    vertex_value = cached_v;
                    shade_uv <<= 8;
                    scratch->texture_v = shade_uv;
                    texture_height = scratch->bottom;
                    texture_right = scratch->right + shade_u;
                    vertex_value += texture_height;
                    vertex_value <<= 8;
                    scratch->bottom = vertex_value;
                    vertex_value = scratch->texture_u;
                    scratch->right = texture_right;
                    coord_bits = texture_entry->clut;
                    shade_uv += vertex_value;
                    coord_bits <<= 0x10;
                    shade_uv |= coord_bits;
                    quad_view->uv0 = shade_uv;
                    coord_bits = scratch->texture_v;
                    shade_uv = scratch->right;
                    vertex_value = (s16)texture_entry->tpage;
                    coord_bits += shade_uv;
                    vertex_value <<= 0x10;
                    coord_bits |= vertex_value;
                    quad_view->uv1.word = coord_bits;
                    coord_bits = (u16) scratch->bottom;
                    vertex_value = (u16) scratch->texture_u;
                    coord_bits += vertex_value;
                    quad_view->uv2.half = coord_bits;
                    vertex_value = (u16) scratch->bottom;
                    coord_bits = quad_view->uv1.u;
                    shade_uv = (u16) scratch->right;
                    coord_bits -= 1;
                    vertex_value += shade_uv;
                    quad_view->uv1.u = coord_bits;
                    quad_view->uv3.half = vertex_value;
                    coord_bits = quad_view->uv3.b.u;
                    vertex_value = quad_view->uv2.b.v;
                    coord_bits -= 1;
                    vertex_value -= 1;
                    quad_view->uv3.b.u = coord_bits;
                    quad_view->uv2.b.v = vertex_value;
                    coord_bits = quad_view->uv3.b.v;
                    coord_bits -= 1;
                    quad_view->uv3.b.v = coord_bits;
                    shade_uv = (u32)(texture_entry - scratch->parts) / 12;
                    texture_entry += 1;
                    AddPrim(scratch->order_tags + (u32)shade_uv,
                        packet_buffer, texture_height);
                    packet_buffer += 0x34;
                    quad_index += 1;
                } while (quad_index < 2);
                visible_strips += 1;
            }
        }
    }
    {
        u8 *end_cursor = 0;
        if (visible_strips != 0) {
            end_cursor = packet_buffer;
        }
        return end_cursor;
    }
}
