#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
/* Waving textured sprite strips and linked shaded particle rendering. */
#include "engine/graphics/sprite_scratch.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "dungeon/effect/sprite/draw.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"

/* Projects waving sprite strips, queues visible textured quads, and invokes custom part callbacks. */
void render_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *sprite, s32 depth_offset)
{
    SpriteQuadScratch *layout;
    SpritePartCommand *part;
    SpriteQuadPacket *packet;
    s32 angle;
    s32 half;
    s32 strip_x;
    MATRIX rotation;
    s16 top_x[2];
    s16 bottom_x[2];
    s16 top_y[2];
    s16 bottom_y[2];
    s16 depth_bias;
    u16 end_column;
    s16 column;
    s32 texture_u;
    GpuContext *graphics;
    s32 column_or_x;
    s32 packed_uv;
    s32 texture_value;
    s32 first_column;
    GameWork *work;
    s32 position_z;

    work = &g_game_work;
    graphics = work->draw_buffer;
    layout = SPRITE_SCRATCH;

    layout->ordering_table = &graphics->orderTag[GPU_ORDER_DEPTH_BASE];
    layout->matrix_D0.t[0] = position->x.w.i;
    layout->matrix_D0.t[1] = position->y.w.i;
    position_z = position->z.w.i;
    layout->matrix_D0.t[2] = position_z;
    packet = graphics->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;
    depth_bias = depth_offset;
    PushMatrix();
    layout->input.vx = sprite->scale_x * 2;
    layout->input.vy = sprite->scale_y * 2;
    layout->input.vz = 0x2000;
    layout->angles.vx = sprite->angle_x;
    layout->angles.vz = sprite->angle_z;
    layout->angles.vy = sprite->angle_y;
    RotMatrix(&layout->angles, &layout->matrix_D0);
    ReadRotMatrix(&rotation);
    CompMatrix(&rotation, &layout->matrix_D0, &layout->matrix_50);
    ScaleMatrix(&layout->matrix_50, &layout->input);
    SetTransMatrix(&layout->matrix_50);
    SetRotMatrix(&layout->matrix_50);
    part = sprite->source;
    layout->sprite_flags = sprite->flags;

    for (;; part++) {
        if (!(part->flags & SPRITE_PART_CALLBACK)) {
            SpritePartTexture *first_part;
            s16 start_x;
            s32 half_height_offset;

            angle = geometry->angle;
            first_column = part->data.texture.u0;
            texture_value = first_column + part->data.texture.width;
            first_part = sprite->source;
            end_column = texture_value;
            /* BYTES: the offset bytes are read unsigned and extended by hand; read as signed members they are loaded with their sign. */
            start_x = (u8)first_part->offset_x;
            start_x = (s8)start_x;
            column = first_column;
            strip_x = start_x;
            for (half = 0; half < 2; half++) {
                top_x[half] = bottom_x[half] = top_y[half] = bottom_y[half] = 0x7D00;
            }

            do {
                column_or_x = column;
                texture_u = column_or_x;
                for (half = 0; half < 2; half++) {
                    s32 left_z;
                    s32 right_z;
                    s32 edge_x;
                    s16 edge_y;
                    s32 strip_height;

                    part = sprite->source;
                    if (half == 0) {
                        s32 half_height;
                        s32 texture_v;
                        layout->uv_u_start = texture_u;
                        texture_v = part->data.texture.v0;
                        layout->uv_u_extent = 1;
                        layout->uv_v_start = texture_v;
                        half_height = part->data.texture.height >> 1;
                        layout->uv_v_extent = half_height;
                    } else {
                        s32 half_height;
                        s32 texture_v;
                        layout->uv_u_start = texture_u;
                        texture_v = part->data.texture.v0;
                        half_height_offset = part->data.texture.height;
                        layout->uv_u_extent = 1;
                        half_height_offset = (u32)half_height_offset >> 1;
                        texture_v += half_height_offset;
                        layout->uv_v_start = texture_v;
                        half_height = part->data.texture.height >> 1;
                        layout->uv_v_extent = half_height;
                    }
                    left_z = (rsin(angle) * geometry->amplitude) >> 0x10;
                    layout->vertices[0].vz = layout->vertices[2].vz = left_z;
                    angle += geometry->angle_step;
                    if (angle > ANGLE_FULL_TURN) {
                        angle -= ANGLE_FULL_TURN;
                    }
                    right_z = (rsin(angle) * geometry->amplitude) >> 0x10;
                    layout->vertices[1].vz = layout->vertices[3].vz = right_z;
                    angle -= geometry->angle_step;
                    if (angle < 0) {
                        angle += ANGLE_FULL_TURN;
                    }
                    if ((part->flags ^ layout->sprite_flags) & SPRITE_PART_FLIP_X) {
                        s32 left_x, width;
                        left_x = -strip_x;
                        width = (u16)layout->uv_u_extent;
                        layout->vertices[0].vx = layout->vertices[2].vx = left_x;

                        edge_x = left_x - width;
                    } else {
                        s32 width;
                        width = (u16)layout->uv_u_extent;
                        layout->vertices[0].vx = layout->vertices[2].vx = strip_x;
                        edge_x = strip_x + width;
                    }
                    layout->vertices[1].vx = layout->vertices[3].vx = edge_x;
                    if ((part->flags ^ layout->sprite_flags) & SPRITE_PART_FLIP_Y) {
                        if (half == 0) {
                            edge_y = part->offset_y;
                            strip_height = (u16)layout->uv_v_extent;
                            edge_y = -edge_y;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y -= strip_height;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        } else {
                            s16 offset_y;
                            edge_y = (u8)part->offset_y;
                            edge_y = (s8)edge_y;
                            strip_height = (u16)layout->uv_v_extent;
                            position_z = -edge_y;
                            texture_value = strip_height;
                            offset_y = position_z;
                            offset_y -= strip_height;
                            layout->vertices[0].vy = layout->vertices[1].vy = offset_y;
                            offset_y -= texture_value;
                            layout->vertices[2].vy = layout->vertices[3].vy = offset_y;
                        }
                    } else {
                        if (half == 0) {
                            edge_y = part->offset_y;
                            strip_height = (u16)layout->uv_v_extent;
                            edge_y = (s8)edge_y;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y += strip_height;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        } else {
                            edge_y = part->offset_y;
                            strip_height = (u16)layout->uv_v_extent;
                            edge_y = (s8)edge_y;
                            texture_value = strip_height;
                            edge_y += strip_height;
                            layout->vertices[0].vy = layout->vertices[1].vy = edge_y;
                            edge_y += texture_value;
                            layout->vertices[2].vy = layout->vertices[3].vy = edge_y;
                        }
                    }
                    layout->sort_depth = (RotAverage4(&layout->vertices[0], &layout->vertices[1], &layout->vertices[2], &layout->vertices[3],
                                                  &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word,
                                                  &layout->depth_cue, &layout->gte_flag)
                                    - depth_bias) - 6;
                    if (top_x[half] != 0x7D00) {
                        packet->xy0.parts.x = top_x[half];
                        packet->xy0.parts.y = top_y[half];
                        packet->xy2.parts.x = bottom_x[half];
                        packet->xy2.parts.y = bottom_y[half];
                    }
                    top_x[half] = packet->xy1.parts.x;
                    bottom_x[half] = packet->xy3.parts.x;
                    top_y[half] = packet->xy1.parts.y;
                    bottom_y[half] = packet->xy3.parts.y;
                    if (layout->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                        if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                            SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                            s32 render_flags;

                            /* Only the packet length byte changes here. */
                            setlen(packet, GPU_POLY_FT4_LENGTH);
                            sprite->flags &= ~SPRITE_OFFSCREEN;
                            layout->uv_u_extent += layout->uv_u_start;
                            if (layout->uv_u_extent & 0x100) {
                                layout->uv_u_extent--;
                            }
                            layout->uv_v_extent += layout->uv_v_start;
                            if (layout->uv_v_extent & 0x100) {
                                layout->uv_v_extent--;
                            }
                            layout->uv_v_start <<= 8;
                            layout->uv_v_extent <<= 8;
                            if (layout->sprite_flags & SPRITE_OWN_CLUT) {
                                packet->tex0.halves.attr = sprite->clut;
                            } else {
                                packet->tex0.halves.attr = sprite->clut + part->clut;
                            }
                            packet->tex0.halves.uv = layout->uv_v_start + layout->uv_u_start;
                            packet->tex1.halves.uv = layout->uv_v_start + layout->uv_u_extent;
                            if (sprite->tpage_abr) {
                                packet->tex1.halves.attr = sprite->tpage_abr + (part->tpage & ~BLEND_MASK);
                            } else {
                                packet->tex1.halves.attr = part->tpage;
                            }
                            packed_uv = (u16)layout->uv_v_extent;
                            packed_uv = packed_uv + (u16)layout->uv_u_start;
                            packet->tex2.halves.uv = packed_uv;
                            packed_uv = (u16)layout->uv_v_extent;
                            texture_value = (u16)layout->uv_u_extent;
                            column_or_x = packet->xy0.parts.x;
                            packed_uv = packed_uv + texture_value;
                            packet->tex3.halves.uv = packed_uv;
                            if (packet->xy3.parts.x < column_or_x) {
                                packet->tex1.bytes.u--;
                                packet->tex3.bytes.u--;
                            }
                            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                                packet->tex2.bytes.v--;
                                packet->tex3.bytes.v--;
                            }
                            texture_value = part->code;
                            sprite->color.c.code = texture_value;
                            render_flags = layout->sprite_flags;
                            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                                if (render_flags & SPRITE_SEMI_TRANS) {
                                    sprite->color.c.code |= GPU_CODE_SEMI_TRANS;
                                } else {
                                    sprite->color.c.code &= ~GPU_CODE_SEMI_TRANS;
                                }
                            }
                            packet->color.word = sprite->color.word;
                            addPrim(&layout->ordering_table[layout->sort_depth], packet);
                            packet++;
                        }
                    }
                }
                angle += geometry->angle_step;
                if (angle > ANGLE_FULL_TURN) {
                    angle -= ANGLE_FULL_TURN;
                }
                column++;
                strip_x += 1;
            } while (column != end_column);
        } else {
            SpritePartCallback callback;

            callback = part->data.callback;
            if (callback != 0) {
                callback(geometry, position, sprite, part);
            }
        }
        if ((s8)part->flags < 0) {
            break;
        }
    }
    PopMatrix();
    work->draw_buffer->packetCursor = packet;
}

/* Draws textured parts for every linked effect node using each node's position, appearance, and depth
   bias. */
s32 draw_linked_bolt_bursts(BoltBurst *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    for (;;) {
        render_textured_effect_parts(body, position, sprite, sprite->depth_bias);
        node = NODE_HEADER(body)->chain_next;
        if (node == 0) {
            break;
        }
        body = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}

/* Projects linked points and queues visible square particles with color scaled by each point's intensity. */
s32 draw_linked_shaded_tiles(JitteredCountdownParticleBody *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite)
{
    JitteredCountdownParticleBody *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 color_value;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                       &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color.word;

            tile->color.c.r = tile->color.c.r * point->brightness / 128;

            tile->color.c.g = tile->color.c.g * point->brightness / 128;

            color_value = tile->color.c.b * point->brightness;
            tile->color.c.b = (color_value / 128);

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, 0, draw_page, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != 0) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Maps a random low bit to either -1 or 1. */
s32 choose_random_sign(void) {
    s32 sign;

    sign = rand() & 1;
    if (sign == 0) {
        sign = -1;
    }
    return sign;
}
