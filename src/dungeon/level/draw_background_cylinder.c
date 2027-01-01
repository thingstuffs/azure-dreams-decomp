/* Draws the cylindrical background: walks its segments both ways round and projects each as strips of textured
 * quads. */
#include "shared/gpu_packets.h"
#include "dungeon/level/draw_background_cylinder.h"
#include "dungeon/actor.h"

#define DEPTH_STRIP_QUADS 2

/* Draws the backdrop cylinder around the camera: strips in both directions until a segment is out of view. */
s32 draw_background_cylinder(ObjectPhaseBody *shape, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 raw_x;
    s32 raw_y;
    s32 forward_y;
    s32 end_x;
    s32 raw_y_2;
    ShadedTexturedQuad *reverse_cursor;
    s32 reverse_y;
    s32 end_x_2;
    ShadedTexturedQuad *packet_cursor = NULL;
    ShadedTexturedQuad *cursor;
    s16 angle;
    s16 next_angle;
    s16 segment_angle;
    s16 start_x;
    s32 end_y;
    s16 edge_y;
    s16 edge_x;
    DepthStripScratch *scratch = (DepthStripScratch *)0x1F800000;
    GameWork *gw = &g_game_work;
    GpuContext *draw_buffer;
    s16 start_angle;
    SpritePartCommand *segment_data;
    s32 rotation;
    u16 flags;
    s32 primitive_code;
    s32 offset_x;
    s32 offset_y;

    draw_buffer = gw->draw_buffer;
    packet_cursor = draw_buffer->packetCursor;
    scratch->order_tags = &draw_buffer->orderTag[GPU_ORDER_BEFORE_SCENE];
    segment_data = sprite->source;
    scratch->parts = segment_data;
    offset_x = (u16)gw->view.view_offset.parts.vx;
    offset_y = (u16)gw->view.view_offset.parts.vy;
    primitive_code = segment_data->code;
    flags = sprite->flags;
    sprite->color.c.cd = primitive_code;
    if (flags & SPRITE_SET_SEMI_TRANS) {
        if (flags & SPRITE_SEMI_TRANS) {
            sprite->color.c.cd = primitive_code | GPU_CODE_SEMI_TRANS;
        } else {
            sprite->color.c.cd = primitive_code & ~GPU_CODE_SEMI_TRANS;
        }
    }

    angle = (u8)shape->angle_offset;
    rotation = (u16)gw->view.camera_rotation.parts.viewAngle;
    angle += 0xc00;
    angle -= (rotation + 0x80) & 0xf00;
    segment_angle = angle;
    start_angle = angle;

    start_x = rcos(angle) * 6 - offset_x;
    forward_y = rsin(angle) * 6;
    edge_y = forward_y - offset_y;
    for (;;) {
        next_angle = segment_angle;
        next_angle += 0x80;
        angle = next_angle;
        scratch->vertices[0].vx = scratch->vertices[2].vx = start_x;
        scratch->vertices[0].vy = scratch->vertices[2].vy = edge_y;
        raw_x = rcos(angle);
        edge_x = (raw_x * 6) - offset_x;
        raw_y = rsin(angle);
        end_y = (raw_y * 6) - offset_y;
        scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = end_y;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, packet_cursor, 0);
        next_angle += 0x80;
        if (cursor == NULL)
            break;
        packet_cursor = cursor;
        segment_angle = next_angle;
        scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
        scratch->vertices[0].vy = scratch->vertices[2].vy = end_y;
        end_x = rcos(next_angle) * 6 - offset_x;
        start_x = end_x;
        forward_y = rsin(next_angle) * 6 - offset_y;
        edge_y = forward_y;
        scratch->vertices[1].vx = scratch->vertices[3].vx = end_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = forward_y;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, packet_cursor, 1);
        if (cursor == NULL)
            break;
        packet_cursor = cursor;
    }

    angle = start_angle;
    start_x = rcos(angle) * 6 - offset_x;
    edge_y = rsin(angle) * 6 - offset_y;

    for (;;) {
        s32 segment_end_y;
        next_angle = start_angle;
        next_angle -= 0x80;
        angle = next_angle;
        scratch->vertices[1].vx = scratch->vertices[3].vx = start_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = edge_y;
        raw_x = rcos(angle);
        edge_x = raw_x * 6 - offset_x;
        raw_y_2 = rsin(angle);
        reverse_cursor = packet_cursor;
        reverse_y = raw_y_2 * 6;
        segment_end_y = reverse_y - offset_y;
        scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
        scratch->vertices[0].vy = scratch->vertices[2].vy = segment_end_y;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, reverse_cursor, 1);
        next_angle -= 0x80;
        if (cursor == NULL)
            break;
        packet_cursor = cursor;
        start_angle = next_angle;
        scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
        scratch->vertices[1].vy = scratch->vertices[3].vy = segment_end_y;
        end_x_2 = rcos(next_angle) * 6 - offset_x;
        start_x = end_x_2;
        reverse_y = rsin(next_angle) * 6 - offset_y;
        edge_y = reverse_y;
        reverse_cursor = packet_cursor;
        scratch->vertices[0].vx = scratch->vertices[2].vx = end_x_2;
        scratch->vertices[0].vy = scratch->vertices[2].vy = reverse_y;
        next_angle = 0;
        cursor = project_depth_strips_and_quads(shape, sprite, scratch, reverse_cursor, next_angle);
        if (cursor == NULL)
            break;
        packet_cursor = cursor;
    }
    gw->draw_buffer->packetCursor = packet_cursor;
    return 0;
}

#define CHECK_STRIP_CORNER(point, biased_y, visible) { \
    if ((point).parts.x >= -32 && (point).parts.x <= 352) { \
        (biased_y) = (point).parts.y + 32; \
        (visible) = (biased_y) < 289; \
    } \
}

#define SHADE_STRIP_EDGE(pair, first, second, level) { \
    (pair)[0].first.c.b = (level); \
    (pair)[0].second.c.b = (level); \
    (pair)[1].second.c.b = (level); \
    (pair)[1].first.c.b = (level); \
    (pair)[0].first.c.g = (level); \
    (pair)[0].second.c.g = (level); \
    (pair)[1].second.c.g = (level); \
    (pair)[1].first.c.g = (level); \
    (pair)[0].first.c.r = (level); \
    (pair)[0].second.c.r = (level); \
    (pair)[1].second.c.r = (level); \
    (pair)[1].first.c.r = (level); \
}

/* Projects depth strips and queues visible textured quad pairs with distance shading. */
ShadedTexturedQuad *project_depth_strips_and_quads(ObjectPhaseBody *origin, SpriteFrameState *unused_sprite,
                                                   DepthStripScratch *scratch, ShadedTexturedQuad *packet_buffer,
                                                   s16 texture_bank) {
    s32 shade_uv_or_tag_index;
    s32 shade_u;
    s32 next_shade;
    s32 shade_or_height;
    s32 z_shade_or_uv;
    s32 end_z;
    s32 texture_bits;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner2_visible;
    s32 corner3_visible;
    s32 either_first_corner_visible;
    s32 any_first_three_visible;
    s32 visible_strips;
    SpritePartCommand *texture_entry;
    s32 quad_index;
    s32 strip_index;
    u16 y_or_shade_flag;
    u16 use_shade_offset;

    (void)unused_sprite;
    visible_strips = 0;
    use_shade_offset = (s16)origin->phase >= DEPTH_STRIP_HEIGHT;
    z_shade_or_uv = origin->phase - 7 * DEPTH_STRIP_HEIGHT;
    end_z = origin->phase - 6 * DEPTH_STRIP_HEIGHT;
    scratch->vertices[0].vz = scratch->vertices[1].vz = z_shade_or_uv;
    scratch->vertices[2].vz = scratch->vertices[3].vz = end_z;
    for (strip_index = 0; strip_index < DEPTH_STRIP_COUNT; strip_index++) {
        /* Step down once before projecting the first strip. */
        scratch->vertices[0].vz += DEPTH_STRIP_HEIGHT;
        scratch->vertices[1].vz += DEPTH_STRIP_HEIGHT;
        scratch->vertices[2].vz += DEPTH_STRIP_HEIGHT;
        scratch->vertices[3].vz += DEPTH_STRIP_HEIGHT;
        if (RotNclip4(&scratch->vertices[0], &scratch->vertices[1],
                      &scratch->vertices[2], &scratch->vertices[3],
                      &scratch->screen[0].word, &scratch->screen[1].word,
                      &scratch->screen[2].word, &scratch->screen[3].word,
                      &scratch->depth_step, &scratch->projection_C0,
                      &scratch->projection_94) > 0) {
            corner0_visible = 0;
            CHECK_STRIP_CORNER(scratch->screen[0], y_or_shade_flag, corner0_visible);
            corner1_visible = 0;
            CHECK_STRIP_CORNER(scratch->screen[1], y_or_shade_flag, corner1_visible);
            corner2_visible = 0;
            either_first_corner_visible = corner0_visible | corner1_visible;
            CHECK_STRIP_CORNER(scratch->screen[2], y_or_shade_flag, corner2_visible);
            corner3_visible = 0;
            any_first_three_visible = either_first_corner_visible | corner2_visible;
            CHECK_STRIP_CORNER(scratch->screen[3], y_or_shade_flag, corner3_visible);
            if ((any_first_three_visible | corner3_visible) != 0) {
                packet_buffer[0].xy0.word = scratch->screen[0].word;
                packet_buffer[0].xy2.word = scratch->screen[2].word;
                packet_buffer[1].xy1.word = scratch->screen[1].word;
                packet_buffer[1].xy3.word = scratch->screen[3].word;
                /* The two quads meet at the midpoint of each horizontal edge. */
                packet_buffer[0].xy1.parts.x = packet_buffer[1].xy0.parts.x =
                    (scratch->screen[0].parts.x + scratch->screen[1].parts.x) >> 1;
                packet_buffer[0].xy3.parts.x = packet_buffer[1].xy2.parts.x =
                    (scratch->screen[2].parts.x + scratch->screen[3].parts.x) >> 1;
                packet_buffer[0].xy1.parts.y = packet_buffer[1].xy0.parts.y =
                    (scratch->screen[0].parts.y + scratch->screen[1].parts.y) >> 1;
                packet_buffer[0].xy3.parts.y = packet_buffer[1].xy2.parts.y =
                    (scratch->screen[2].parts.y + scratch->screen[3].parts.y) >> 1;
                scratch->depth_step = scratch->vertices[0].vz % DEPTH_STRIP_HEIGHT;
                scratch->depth_step /= 0x100;
                y_or_shade_flag = use_shade_offset;
                if (y_or_shade_flag != 0) {
                    scratch->depth_step += DEPTH_STRIP_SHADE_STEP;
                }
                shade_uv_or_tag_index = COLOR_NEUTRAL_LEVEL;
                shade_u = DEPTH_STRIP_START_SHADE - ((u16)scratch->depth_step + strip_index * DEPTH_STRIP_SHADE_STEP);
                shade_or_height = (s16)shade_u;
                next_shade = shade_u;
                if (shade_or_height < COLOR_NEUTRAL_LEVEL + 1) {
                    shade_uv_or_tag_index = shade_u;
                    if (shade_or_height < 0) {
                        shade_uv_or_tag_index = 0;
                    }
                }
                z_shade_or_uv = next_shade - DEPTH_STRIP_SHADE_STEP;
                next_shade = z_shade_or_uv;
                z_shade_or_uv <<= 16;
                SHADE_STRIP_EDGE(packet_buffer, color0, color1, shade_uv_or_tag_index);
                shade_uv_or_tag_index = z_shade_or_uv >> 16;
                if (shade_uv_or_tag_index >= COLOR_NEUTRAL_LEVEL + 1) {
                    next_shade = COLOR_NEUTRAL_LEVEL;
                } else if (shade_uv_or_tag_index < 0) {
                    next_shade = 0;
                }
                SHADE_STRIP_EDGE(packet_buffer, color2, color3, next_shade);
                /* Alternate between the two pairs in this texture set. */
                texture_entry = scratch->parts + (((strip_index & 1) << 1) + (texture_bank << 2));
                for (quad_index = 0; quad_index < DEPTH_STRIP_QUADS; quad_index++) {
                    u32 top_v;
                    s32 texture_byte;
                    s32 right_u;
                    u32 part_index;

                    SetPolyGT4(packet_buffer);
                    texture_byte = texture_entry->data.texture.u0;
                    scratch->texture_u = texture_byte;
                    texture_byte = texture_entry->data.texture.v0;
                    scratch->texture_v = texture_byte;
                    shade_u = scratch->texture_u;
                    texture_byte = texture_entry->data.texture.width;
                    scratch->width_then_right_u = texture_byte;
                    top_v = scratch->texture_v;
                    shade_uv_or_tag_index = top_v;
                    scratch->height_then_packed_bottom_v = texture_entry->data.texture.height;
                    /* Turn width and height into the far edges, with V in the high byte. */
                    texture_bits = top_v;
                    shade_uv_or_tag_index <<= SPRITE_UV_COMPONENT_BITS;
                    scratch->texture_v = shade_uv_or_tag_index;
                    shade_or_height = scratch->height_then_packed_bottom_v;
                    right_u = scratch->width_then_right_u + shade_u;
                    texture_bits += shade_or_height;
                    texture_bits <<= SPRITE_UV_COMPONENT_BITS;
                    scratch->height_then_packed_bottom_v = texture_bits;
                    texture_bits = scratch->texture_u;
                    scratch->width_then_right_u = right_u;
                    /* The top corners carry the palette and texture page above their UVs. */
                    z_shade_or_uv = texture_entry->clut;
                    shade_uv_or_tag_index += texture_bits;
                    z_shade_or_uv <<= 16;
                    shade_uv_or_tag_index |= z_shade_or_uv;
                    packet_buffer->uv0.word = shade_uv_or_tag_index;
                    z_shade_or_uv = scratch->texture_v;
                    shade_uv_or_tag_index = scratch->width_then_right_u;
                    texture_bits = (s16)texture_entry->tpage;
                    z_shade_or_uv += shade_uv_or_tag_index;
                    texture_bits <<= 16;
                    z_shade_or_uv |= texture_bits;
                    packet_buffer->uv1.word = z_shade_or_uv;
                    packet_buffer->uv2.halves.uv = scratch->height_then_packed_bottom_v + scratch->texture_u;
                    packet_buffer->uv3.halves.uv = scratch->height_then_packed_bottom_v + scratch->width_then_right_u;
                    /* Trim the last column and row without borrowing across texel bytes. */
                    packet_buffer->uv1.bytes.u--;
                    packet_buffer->uv3.bytes.u--;
                    packet_buffer->uv2.bytes.v--;
                    packet_buffer->uv3.bytes.v--;
                    /* Each group of twelve commands shares one ordering tag. */
                    part_index = texture_entry - scratch->parts;
                    shade_uv_or_tag_index = part_index / 12;
                    texture_entry += 1;
                    AddPrim(scratch->order_tags + shade_uv_or_tag_index,
                            packet_buffer, shade_or_height);
                    packet_buffer++;
                }
                visible_strips++;
            }
        }
    }
    return visible_strips != 0 ? packet_buffer : NULL;
}
