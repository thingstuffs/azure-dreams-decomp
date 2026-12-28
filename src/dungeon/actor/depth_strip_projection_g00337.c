/* Processes circular segments and projects depth strips and quads. */
#include "shared/gpu_packets.h"
#include "dungeon/actor/depth_strip_projection_g00337.h"
#include "dungeon/actor.h"

/* Processes circular segments in both directions and saves the last successful result. */
s32 draw_background_cylinder(ObjectPhaseBody *shape, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 raw_x;
    s32 raw_y;
    s32 scaled_coord;
    s32 end_x;
    s32 raw_y_2;
    ShadedTexturedQuad *call_previous;
    s32 scaled_coord_2;
    s32 end_x_2;
    ShadedTexturedQuad *last_result = 0;
    ShadedTexturedQuad *cursor;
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
    segment_data = sprite->source;
    scratch->parts = segment_data;
    offset_x = (u16)gw->view.view_offset.parts.vx;
    offset_y = (u16)gw->view.view_offset.parts.vy;
    segment_byte = segment_data->code;
    flags = sprite->flags;
    sprite->color.c.code = segment_byte;
    if (flags & SPRITE_SET_SEMI_TRANS) {
        if (flags & SPRITE_SEMI_TRANS) {
            sprite->color.c.code = segment_byte | GPU_CODE_SEMI_TRANS;
        } else {
            sprite->color.c.code = segment_byte & ~GPU_CODE_SEMI_TRANS;
        }
    }

    angle = (u8)shape->angle_offset;
    rotation = (u16)gw->view.camera_rotation.parts.viewAngle;
    angle += 0xc00;
    angle -= (rotation + 0x80) & 0xf00;
    angle_step = angle;
    start_angle = angle;

    start_x = rcos(angle) * 6 - offset_x;
    scaled_coord = rsin(angle) * 6;
    coord = scaled_coord - offset_y;
    for (;;) {
        next_angle = angle_step;
        next_angle += 0x80;
        angle = next_angle;
        scratch->vertices[0].vx = scratch->vertices[2].vx = start_x;
        scratch->vertices[0].vy = scratch->vertices[2].vy = coord;
        raw_x = rcos(angle);
        coord = (raw_x * 6) - offset_x;
        raw_y = rsin(angle);
        end_y = (raw_y * 6) - offset_y;
        scratch->vertices[1].vx = scratch->vertices[3].vx = coord;
        scratch->vertices[1].vy = scratch->vertices[3].vy = end_y;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, last_result, 0);
        next_angle += 0x80;
        if (cursor == 0)
            break;
        last_result = cursor;
        angle_step = next_angle;
        scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
        scratch->vertices[0].vy = scratch->vertices[2].vy = end_y;
        end_x = rcos(next_angle) * 6 - offset_x;
        start_x = end_x;
        scaled_coord = rsin(next_angle) * 6 - offset_y;
        coord = scaled_coord;
        scratch->vertices[1].vx = scratch->vertices[3].vx = end_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = scaled_coord;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, last_result, 1);
        if (cursor == 0)
            break;
        last_result = cursor;
    }

    angle = start_angle;
    start_x = rcos(angle) * 6 - offset_x;
    coord = rsin(angle) * 6 - offset_y;

    for (;;) {
        s32 segment_end_y;
        next_angle = start_angle;
        next_angle -= 0x80;
        angle = next_angle;
        scratch->vertices[1].vx = scratch->vertices[3].vx = start_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = coord;
        raw_x = rcos(angle);
        coord = raw_x * 6 - offset_x;
        raw_y_2 = rsin(angle);
        call_previous = last_result;
        scaled_coord_2 = raw_y_2 * 6;
        segment_end_y = scaled_coord_2 - offset_y;
        scratch->vertices[0].vx = scratch->vertices[2].vx = coord;
        scratch->vertices[0].vy = scratch->vertices[2].vy = segment_end_y;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, call_previous, 1);
        next_angle -= 0x80;
        if (cursor == 0)
            break;
        last_result = cursor;
        start_angle = next_angle;
        scratch->vertices[1].vx = scratch->vertices[3].vx = coord;
        scratch->vertices[1].vy = scratch->vertices[3].vy = segment_end_y;
        end_x_2 = rcos(next_angle) * 6 - offset_x;
        start_x = end_x_2;
        scaled_coord_2 = rsin(next_angle) * 6 - offset_y;
        coord = scaled_coord_2;
        call_previous = last_result;
        scratch->vertices[0].vx = scratch->vertices[2].vx = end_x_2;
        scratch->vertices[0].vy = scratch->vertices[2].vy = scaled_coord_2;
        next_angle = 0;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, call_previous, next_angle);
        if (cursor == 0)
            break;
        last_result = cursor;
    }
    gw->draw_buffer->packetCursor = last_result;
    return 0;
}

/* Projects depth strips and queues visible textured quad pairs with distance shading. */
ShadedTexturedQuad *project_depth_strips_and_quads(ObjectPhaseBody *origin, SpriteFrameState *unused_sprite, DepthStripScratch *scratch, ShadedTexturedQuad *packet_buffer, s16 texture_arg) {
    u32 cached_v;
    s32 shade_uv;
    s32 info_byte;
    s32 shade_u;
    s32 clamp_vertex;
    s32 texture_height;
    s32 coord_bits;
    s32 vertex_value;
    s32 texture_right;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner2_visible;
    s32 corner3_visible;
    s32 first_two_visible;
    s32 first_three_visible;
    s32 visible_strips;
    SpritePartCommand *texture_entry;
    s32 quad_index;
    s32 strip_index;
    u16 screen_y;
    s16 texture_index;
    u16 shade_offset;

    (void)unused_sprite;
    visible_strips = 0;
    texture_index = texture_arg;
    shade_offset = (s16)origin->phase >= 0xE00;
    coord_bits = origin->phase - 0x6200;
    vertex_value = origin->phase - 0x5400;
    scratch->vertices[0].vz = scratch->vertices[1].vz = coord_bits;
    scratch->vertices[2].vz = scratch->vertices[3].vz = vertex_value;
    for (strip_index = 0; strip_index < 0xE; strip_index++) {
        scratch->vertices[0].vz += 0xE00;
        scratch->vertices[1].vz += 0xE00;
        scratch->vertices[2].vz += 0xE00;
        scratch->vertices[3].vz += 0xE00;
        if (RotNclip4(&scratch->vertices[0], &scratch->vertices[1],
                &scratch->vertices[2], &scratch->vertices[3],
                &scratch->screen[0].word, &scratch->screen[1].word,
                &scratch->screen[2].word, &scratch->screen[3].word,
                &scratch->depth_step, &scratch->projection_C0,
                &scratch->projection_94) > 0) {
            corner0_visible = 0;
            if (scratch->screen[0].parts.x >= -0x20 && scratch->screen[0].parts.x <= 0x160) {
                screen_y = scratch->screen[0].parts.y + 0x20;
                corner0_visible = screen_y < 0x121;
            }
            corner1_visible = 0;
            if (scratch->screen[1].parts.x >= -0x20 && scratch->screen[1].parts.x <= 0x160) {
                screen_y = scratch->screen[1].parts.y + 0x20;
                corner1_visible = screen_y < 0x121;
            }
            corner2_visible = 0;
            first_two_visible = corner0_visible | corner1_visible;
            if (scratch->screen[2].parts.x >= -0x20 && scratch->screen[2].parts.x <= 0x160) {
                screen_y = scratch->screen[2].parts.y + 0x20;
                corner2_visible = screen_y < 0x121;
            }
            corner3_visible = 0;
            first_three_visible = first_two_visible | corner2_visible;
            if (scratch->screen[3].parts.x >= -0x20 && scratch->screen[3].parts.x <= 0x160) {
                screen_y = scratch->screen[3].parts.y + 0x20;
                corner3_visible = screen_y < 0x121;
            }
            if ((first_three_visible | corner3_visible) != 0) {
                packet_buffer[0].xy0.word = scratch->screen[0].word;
                packet_buffer[0].xy2.word = scratch->screen[2].word;
                packet_buffer[1].xy1.word = scratch->screen[1].word;
                packet_buffer[1].xy3.word = scratch->screen[3].word;
                packet_buffer[0].xy1.parts.x = packet_buffer[1].xy0.parts.x = (scratch->screen[0].parts.x + scratch->screen[1].parts.x) >> 1;
                packet_buffer[0].xy3.parts.x = packet_buffer[1].xy2.parts.x = (scratch->screen[2].parts.x + scratch->screen[3].parts.x) >> 1;
                packet_buffer[0].xy1.parts.y = packet_buffer[1].xy0.parts.y = (scratch->screen[0].parts.y + scratch->screen[1].parts.y) >> 1;
                packet_buffer[0].xy3.parts.y = packet_buffer[1].xy2.parts.y = (scratch->screen[2].parts.y + scratch->screen[3].parts.y) >> 1;
                scratch->depth_step = scratch->vertices[0].vz % 0xE00;
                scratch->depth_step /= 0x100;
                screen_y = shade_offset;
                if (screen_y != 0) {
                    scratch->depth_step += 0x10;
                }
                shade_uv = 0x80;
                shade_u = 0xE0 - ((u16)scratch->depth_step + (strip_index << 4));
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
                packet_buffer[0].color0.c.b = shade_uv;
                packet_buffer[0].color1.c.b = shade_uv;
                packet_buffer[1].color1.c.b = shade_uv;
                packet_buffer[1].color0.c.b = shade_uv;
                packet_buffer[0].color0.c.g = shade_uv;
                packet_buffer[0].color1.c.g = shade_uv;
                packet_buffer[1].color1.c.g = shade_uv;
                packet_buffer[1].color0.c.g = shade_uv;
                packet_buffer[0].color0.c.r = shade_uv;
                packet_buffer[0].color1.c.r = shade_uv;
                packet_buffer[1].color1.c.r = shade_uv;
                packet_buffer[1].color0.c.r = shade_uv;
                shade_uv = coord_bits >> 0x10;
                if (shade_uv >= 0x81) {
                    clamp_vertex = 0x80;
                } else if (shade_uv < 0) {
                    clamp_vertex = 0;
                }
                packet_buffer[0].color2.c.b = clamp_vertex;
                packet_buffer[0].color3.c.b = clamp_vertex;
                packet_buffer[1].color3.c.b = clamp_vertex;
                packet_buffer[1].color2.c.b = clamp_vertex;
                packet_buffer[0].color2.c.g = clamp_vertex;
                packet_buffer[0].color3.c.g = clamp_vertex;
                packet_buffer[1].color3.c.g = clamp_vertex;
                packet_buffer[1].color2.c.g = clamp_vertex;
                packet_buffer[0].color2.c.r = clamp_vertex;
                packet_buffer[0].color3.c.r = clamp_vertex;
                packet_buffer[1].color3.c.r = clamp_vertex;
                packet_buffer[1].color2.c.r = clamp_vertex;
                texture_entry = scratch->parts + (((strip_index & 1) << 1) + (texture_index << 2));
                for (quad_index = 0; quad_index < 2; quad_index++) {
                    ShadedTexturedQuad *quad = packet_buffer;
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
                    scratch->bottom = texture_entry->data.texture.height;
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
                    quad->uv0.word = shade_uv;
                    coord_bits = scratch->texture_v;
                    shade_uv = scratch->right;
                    vertex_value = (s16)texture_entry->tpage;
                    coord_bits += shade_uv;
                    vertex_value <<= 0x10;
                    coord_bits |= vertex_value;
                    quad->uv1.word = coord_bits;
                    quad->uv2.halves.uv = scratch->bottom + scratch->texture_u;
                    quad->uv3.halves.uv = scratch->bottom + scratch->right;
                    quad->uv1.bytes.u--;
                    quad->uv3.bytes.u--;
                    quad->uv2.bytes.v--;
                    quad->uv3.bytes.v--;
                    shade_uv = (u32)(texture_entry - scratch->parts) / 12;
                    texture_entry += 1;
                    AddPrim(scratch->order_tags + shade_uv,
                        packet_buffer, texture_height);
                    packet_buffer++;
                }
                visible_strips++;
            }
        }
    }
    return visible_strips != 0 ? packet_buffer : NULL;
}
