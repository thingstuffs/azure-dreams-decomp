#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
/* Waving textured sprite strips and linked shaded particle rendering. */
#include "engine/graphics/sprite_scratch.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/draw.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"

/* Projects waving sprite strips, queues visible textured quads, and invokes custom part callbacks. */
void render_textured_effect_parts(BoltBurst *geometry, ObjectPosition *position, SpriteFrameState *state, s32 depth_offset)
{
    SpriteQuadScratch *scratch;
    SpriteQuadScratch *layout;
    SpritePartTexture *part;
    PolyFT4 *packet;
    s32 angle;
    s32 half;
    s32 strip_x;
    register s32 invalid_coord;
    s32 transform_buf[16];
    u16 depth_bias;
    u16 end_column;
    u16 column;
    s32 texture_u;
    u8 *edge_cache;
    GpuContext *graphics;
    s32 column_or_x;
    s32 packed_uv;
    s32 texture_value;
    s32 first_column;
    void **globals;
    Row_818F2800_S_BODY_6 *cache;
    s32 position_z;

    globals = ((void **)(&g_game_work));
    graphics = globals[0];
    layout = SPRITE_SCRATCH;
    scratch = layout;

    layout->ordering_table = &graphics->orderTag[GPU_ORDER_DEPTH_BASE];
    layout->matrix_D0.t[0] = position->x.w.i;
    layout->matrix_D0.t[1] = position->y.w.i;
    position_z = position->z.w.i;
    layout->matrix_D0.t[2] = position_z;
    packet = graphics->packetCursor;
    state->flags = (u16)(state->flags | 0x8000);
    depth_bias = depth_offset;
    PushMatrix();
    layout->input.vx = state->scale_x * 2;
    layout->input.vy = state->scale_y * 2;
    layout->input.vz = 0x2000;
    layout->angles.vx = state->angle_x;
    layout->angles.vz = state->angle_z;
    layout->angles.vy = state->angle_y;
    RotMatrix(&layout->angles, &layout->matrix_D0);
    ReadRotMatrix(&transform_buf[0]);
    CompMatrix(&transform_buf[0], &layout->matrix_D0, &layout->matrix_50);
    ScaleMatrix(&layout->matrix_50, &layout->input);
    SetTransMatrix(&layout->matrix_50);
    SetRotMatrix(&layout->matrix_50);
    edge_cache = (u8 *)&transform_buf[0];
    {
        s32 init_flags;
        part = state->source;
        init_flags = state->flags;
        invalid_coord = 0x7D00;
        layout->sprite_flags = init_flags;
    }

    /* BYTES: Read offset bytes unsigned before applying signed offsets. */
    do {
        half = 0;
        if (!(part->flags & 0x20)) {
            SpritePartTexture *first_part;
            s16 start_x;
            s32 state_flags;

            angle = geometry->angle;
            first_column = part->u0;
            texture_value = first_column + part->width;
            first_part = state->source;
            end_column = (u16)texture_value;
            start_x = (u8)first_part->offset_x;
            start_x = (s8)start_x;
            column = (u16)first_column;
            strip_x = start_x;
            do {
                ((Row_818F2800_S_BODY_5 *)(edge_cache + half * 2))->unk_38 = (s16)invalid_coord;
                ((Row_818F2800_S_BODY_5 *)(edge_cache + half * 2))->unk_30 = (s16)invalid_coord;
                ((Row_818F2800_S_BODY_5 *)(edge_cache + half * 2))->unk_28 = (s16)invalid_coord;
                ((Row_818F2800_S_BODY_5 *)(edge_cache + half * 2))->unk_20 = (s16)invalid_coord;
            } while (++half < 2);

            do {
                half = 0;
                column_or_x = column;
                texture_u = (s32)(s16)column_or_x;
                do {
                    part = state->source;
                    if (half == 0) {
                        s32 texture_v;
                        scratch->uv_u_start = texture_u;
                        texture_v = part->v0;
                        scratch->uv_u_extent = 1;
                        scratch->uv_v_start = texture_v;
                        {
                            s32 half_height;
                            half_height = (u32)part->height >> 1;
                            scratch->uv_v_extent = half_height;
                        }
                    } else {
                        s32 texture_v;
                        scratch->uv_u_start = texture_u;
                        texture_v = part->v0;
                        state_flags = part->height;
                        scratch->uv_u_extent = 1;
                        state_flags = (u32)state_flags >> 1;
                        texture_v = texture_v + state_flags;
                        scratch->uv_v_start = texture_v;
                        {
                            s32 half_height;
                            half_height = (u32)part->height >> 1;
                            scratch->uv_v_extent = half_height;
                        }
                    }
                    {
                        s32 left_z;
                        left_z = (rsin(angle) * geometry->amplitude) >> 0x10;
                        scratch->vertices[2].vz = (s16)left_z;
                        scratch->vertices[0].vz = (s16)left_z;
                    }
                    {
                        s32 angle_step;
                        angle_step = geometry->angle_step;
                        angle += angle_step;
                    }
                    if (angle >= 0x1001) {
                        angle -= 0x1000;
                    }
                    {
                        s32 right_z;
                        right_z = (rsin(angle) * geometry->amplitude) >> 0x10;
                        scratch->vertices[3].vz = (s16)right_z;
                        scratch->vertices[1].vz = (s16)right_z;
                    }
                    {
                        s32 angle_step;
                        angle_step = geometry->angle_step;
                        angle -= angle_step;
                    }
                    if (angle < 0) {
                        angle += 0x1000;
                    }
                    {
                        s32 edge_x;
                        if ((part->flags ^ scratch->sprite_flags) & 1) {
                            s32 left_x, width;
                            left_x = -strip_x;
                            width = (u16)scratch->uv_u_extent;
                            scratch->vertices[2].vx = (s16)left_x;
                            scratch->vertices[0].vx = (s16)left_x;

                            edge_x = left_x - width;
                        } else {
                            s32 width;
                            width = (u16)scratch->uv_u_extent;
                            scratch->vertices[2].vx = (s16)strip_x;
                            scratch->vertices[0].vx = (s16)strip_x;
                            edge_x = strip_x + width;
                        }
                        scratch->vertices[3].vx = (s16)edge_x;
                        scratch->vertices[1].vx = (s16)edge_x;
                    }
                    {
                        u16 part_flags;
                        s16 edge_y;
                        part_flags = part->flags;
                        part_flags = scratch->sprite_flags ^ part_flags;
                        if (part_flags & 2) {
                            if (half == 0) {
                                edge_y = (u8)part->offset_y;
                                packed_uv = (u16)scratch->uv_v_extent;
                                edge_y = -(s32)(s8)edge_y;
                                scratch->vertices[1].vy = (s16)edge_y;
                                scratch->vertices[0].vy = (s16)edge_y;
                                edge_y = edge_y - packed_uv;
                                scratch->vertices[3].vy = (s16)edge_y;
                                scratch->vertices[2].vy = (s16)edge_y;
                            } else {
                                s16 offset_y;
                                edge_y = (u8)part->offset_y;
                                edge_y = (s8)edge_y;
                                packed_uv = (u16)scratch->uv_v_extent;
                                position_z = -edge_y;
                                texture_value = packed_uv;
                                offset_y = position_z;
                                offset_y = offset_y - packed_uv;
                                scratch->vertices[1].vy = (s16)offset_y;
                                scratch->vertices[0].vy = (s16)offset_y;
                                offset_y = offset_y - texture_value;
                                scratch->vertices[3].vy = (s16)offset_y;
                                scratch->vertices[2].vy = (s16)offset_y;
                            }
                        } else {
                            if (half == 0) {
                                edge_y = (u8)part->offset_y;
                                packed_uv = (u16)scratch->uv_v_extent;
                                edge_y = (s8)edge_y;
                                scratch->vertices[1].vy = (s16)edge_y;
                                scratch->vertices[0].vy = (s16)edge_y;
                                edge_y = edge_y + packed_uv;
                                scratch->vertices[3].vy = (s16)edge_y;
                                scratch->vertices[2].vy = (s16)edge_y;
                            } else {
                                edge_y = (u8)part->offset_y;
                                packed_uv = (u16)scratch->uv_v_extent;
                                edge_y = (s8)edge_y;
                                texture_value = packed_uv;
                                edge_y = edge_y + packed_uv;
                                scratch->vertices[1].vy = (s16)edge_y;
                                scratch->vertices[0].vy = (s16)edge_y;
                                edge_y = edge_y + texture_value;
                                scratch->vertices[3].vy = (s16)edge_y;
                                scratch->vertices[2].vy = (s16)edge_y;
                            }
                        }
                    }
                    scratch->sort_depth = (RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                                                  &packet->xy0, &packet->xy1, &packet->xy2, &packet->xy3,
                                                  &scratch->depth_cue, &scratch->gte_flag)
                                    - (s32)(s16)depth_bias) - 6;
                    cache = (Row_818F2800_S_BODY_6 *)(half * 2 + (long)edge_cache);
                    if ((s16)cache->unk_20 != invalid_coord) {
                        ((Row_818F2800_S_BODY_7 *)packet)->unk_04 = cache->unk_20;
                        ((Row_818F2800_S_BODY_7 *)packet)->unk_06 = cache->unk_30;
                        ((Row_818F2800_S_BODY_7 *)packet)->unk_14 = cache->unk_28;
                        ((Row_818F2800_S_BODY_7 *)packet)->unk_16 = cache->unk_38;
                    }
                    cache->unk_20 = ((Row_818F2800_S_BODY_7 *)packet)->unk_0C;
                    cache->unk_28 = ((Row_818F2800_S_BODY_7 *)packet)->unk_1C;
                    cache->unk_30 = ((Row_818F2800_S_BODY_7 *)packet)->unk_0E;
                    cache->unk_38 = ((Row_818F2800_S_BODY_7 *)packet)->unk_1E;
                    if ((u32)scratch->sort_depth < 0x1E0U) {
                        s32 top_visible, three_visible, visible0, visible1, visible2, visible3;
                        visible0 = 0;
                        if ((u32)((((Row_818F2800_S_BODY_7 *)packet)->unk_04 + 0x20) & 0xFFFF) < 0x181U) {
                            s32 screen_y;
                            screen_y = (((Row_818F2800_S_BODY_7 *)packet)->unk_06 + 0x20) & 0xFFFF;
                            visible0 = (u32)screen_y < 0x121U;
                        }
                        visible1 = 0;
                        if ((u32)((((Row_818F2800_S_BODY_7 *)packet)->unk_0C + 0x20) & 0xFFFF) < 0x181U) {
                            s32 screen_y;
                            screen_y = (((Row_818F2800_S_BODY_7 *)packet)->unk_0E + 0x20) & 0xFFFF;
                            visible1 = (u32)screen_y < 0x121U;
                        }
                        visible2 = 0;
                        top_visible = visible0 | visible1;
                        if ((u32)((((Row_818F2800_S_BODY_7 *)packet)->unk_14 + 0x20) & 0xFFFF) < 0x181U) {
                            s32 screen_y;
                            screen_y = (((Row_818F2800_S_BODY_7 *)packet)->unk_16 + 0x20) & 0xFFFF;
                            visible2 = (u32)screen_y < 0x121U;
                        }
                        visible3 = 0;
                        three_visible = top_visible | visible2;
                        if ((u32)((((Row_818F2800_S_BODY_7 *)packet)->unk_1C + 0x20) & 0xFFFF) < 0x181U) {
                            s32 screen_y;
                            screen_y = (((Row_818F2800_S_BODY_7 *)packet)->unk_1E + 0x20) & 0xFFFF;
                            visible3 = (u32)screen_y < 0x121U;
                        }
                        if ((three_visible | visible3) != 0) {
                            ((Row_818F2800_S_BODY_7 *)packet)->len = 9;
                            state->flags = (u16)(state->flags & 0x7FFF);
                            {
                                s32 right_u, bottom_v;
                                right_u = scratch->uv_u_extent + scratch->uv_u_start;
                                scratch->uv_u_extent = right_u;
                                if (right_u & 0x100) {
                                    scratch->uv_u_extent = right_u - 1;
                                }
                                bottom_v = scratch->uv_v_extent + scratch->uv_v_start;
                                scratch->uv_v_extent = bottom_v;
                                if (bottom_v & 0x100) {
                                    scratch->uv_v_extent = bottom_v - 1;
                                }
                            }
                            scratch->uv_v_start <<= 8;
                            scratch->uv_v_extent <<= 8;
                            if (scratch->sprite_flags & 0x100) {
                                s32 clut;
                                clut = state->clut;
                                packet->clut = (s16)clut;
                            } else {
                                packed_uv = state->clut;
                                packed_uv = packed_uv + part->clut;
                                packet->clut = (s16)packed_uv;
                            }
                                                                                    /* --- retail word 404 --- */
                            packed_uv = (u16)scratch->uv_v_start;
                            packed_uv = packed_uv + (u16)scratch->uv_u_start;
                            ((Row_818F2800_S_BODY_7 *)packet)->unk_08 = (s16)packed_uv;
                            packed_uv = (u16)scratch->uv_v_start;
                            packed_uv = packed_uv + (u16)scratch->uv_u_extent;
                            ((Row_818F2800_S_BODY_7 *)packet)->unk_10.s16 = (s16)packed_uv;
                            {
                                s32 page_override, texture_page;
                                page_override = state->tpage_abr;
                                if (page_override != 0) {
                                    s32 masked_page;
                                    masked_page = part->tpage & 0xFF9F;
                                    texture_page = page_override + masked_page;
                                } else {
                                    texture_page = part->tpage;
                                }
                                                                                                /* --- retail word 424 --- */
                                packet->tpage = (u16)texture_page;
                            }
                            packed_uv = (u16)scratch->uv_v_extent;
                            packed_uv = packed_uv + (u16)scratch->uv_u_start;
                            ((Row_818F2800_S_BODY_7 *)packet)->unk_18.at00.v = (s16)packed_uv;
                            packed_uv = (u16)scratch->uv_v_extent;
                            texture_value = (u16)scratch->uv_u_extent;
                            column_or_x = (s16)((Row_818F2800_S_BODY_7 *)packet)->unk_04;
                            packed_uv = packed_uv + texture_value;
                            ((Row_818F2800_S_BODY_7 *)packet)->unk_20.at00.v = (s16)packed_uv;
                            if ((s32)(s16)((Row_818F2800_S_BODY_7 *)packet)->unk_1C < column_or_x) {
                                u8 edge_uv, corner_uv;
                                edge_uv = packet->u1;
                                corner_uv = packet->u3;
                                edge_uv = (u8)(edge_uv - 1);
                                corner_uv = (u8)(corner_uv - 1);
                                packet->u1 = edge_uv;
                                packet->u3 = corner_uv;
                            }
                            {
                                s32 top_y;
                                top_y = (s16)((Row_818F2800_S_BODY_7 *)packet)->unk_06;
                                if ((s32)(s16)((Row_818F2800_S_BODY_7 *)packet)->unk_1E < top_y) {
                                    u8 edge_uv, corner_uv;
                                    edge_uv = packet->v2;
                                    corner_uv = packet->v3;
                                    edge_uv = (u8)(edge_uv - 1);
                                    corner_uv = (u8)(corner_uv - 1);
                                    packet->v2 = edge_uv;
                                    packet->v3 = corner_uv;
                                }
                            }
                            texture_value = part->code;
                            state->color.c.code = (u8)texture_value;
                            {
                                s32 render_flags;
                                render_flags = scratch->sprite_flags;
                                if (render_flags & 8) {
                                    if (render_flags & 4) {
                                        s32 blend_command;
                                        blend_command = texture_value | 2;
                                        state->color.c.code = (u8)blend_command;
                                    } else {
                                        s32 opaque_command;
                                        opaque_command = texture_value & 0xFD;
                                        state->color.c.code = (u8)opaque_command;
                                    }
                                }
                            }
                            packet->colorCode = state->color.word;
                            {
                                u32 ot_tag = scratch->ordering_table[scratch->sort_depth];
                                u32 packet_tag = *(u32 *)packet & 0xFF000000;
                                packet->tag = packet_tag | (ot_tag & 0xFFFFFF);
                            }
                            scratch->ordering_table[scratch->sort_depth] =
                                (scratch->ordering_table[scratch->sort_depth] & 0xFF000000)
                            | ((s32)packet & 0xFFFFFF);
                            packet++;
                        }
                    }
                    half += 1;
                } while (half < 2);
                {
                    s32 angle_step;
                    angle_step = geometry->angle_step;
                    angle += angle_step;
                }
                if (angle >= 0x1001) {
                    angle -= 0x1000;
                }
                column = (u16)(column + 1);
                strip_x += 1;
            } while ((s32)(s16)column != (s32)end_column);
        } else {
            void (*callback)(void *, void *, void *, void *);

            callback = ((Row_818F2800_S_BODY_2 *)part)->unk_08.at00u.v;
            if (callback != 0) {
                callback(geometry, position, state, part);
            }
        }
        {
            s32 part_flags;
            part_flags = (s8)part->flags;
            part++;
            if (part_flags < 0) {
                break;
            }
        }
    } while (1);
    PopMatrix();
    ((GpuContext *)(globals[0]))->packetCursor = packet;
}

/* Draws textured parts for every linked effect node using each node's position, appearance, and depth
   bias. */
s32 draw_linked_gap_effects(BoltBurst *state, ObjectPosition *position, SpriteFrameState *appearance) {
    ObjectNodeHeader *node;
    for (;;) {
        render_textured_effect_parts(state, position, appearance, appearance->depth_bias);
        node = NODE_HEADER(state)->chain_next;
        if (node == 0) {
            break;
        }
        state = NODE_BODY(node);
        position = node->position;
        appearance = node->sprite;
    }
    return 0;
}

/* Projects linked points and queues visible square particles with color scaled by each point's intensity. */
s32 draw_linked_shaded_tiles(JitteredCountdownParticleBody *first_point, ObjectPosition *first_position)
{
    JitteredCountdownParticleBody *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    u32 addr_mask = 0x00FFFFFF;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    PointPacket *packet_start;
    u32 tag_mask = 0xFF000000;
    LinkedPointScratch *scratch =
        (LinkedPointScratch *)0x1F800000;
    PointPacket *tile;
    PointPacket *draw_mode;
    GpuContext *final_render_ctx;
    s32 color_value;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ot = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->cursor = packet_start;

    for (;;) {
        tile = scratch->cursor;
        scratch->x = position->x.w.i;
        scratch->y = position->y.w.i;
        scratch->z = position->z.w.i;
        scratch->cursor = tile + 1;
        scratch->index = RotTransPers(scratch, &tile->data,
                                       &scratch->xy, &scratch->depth);

        if (scratch->index < 0x1E0U) {
            ((Row_818F30EC_S_800248EC_2 *)tile)->unk_04.at00.v = point->color.word;

            color_value = (s32)tile->r * point->brightness;
            if (color_value < 0) {
                color_value += 0x7F;
            }
            tile->r = color_value >> 7;

            color_value = (s32)tile->g * point->brightness;
            if (color_value < 0) {
                color_value += 0x7F;
            }
            tile->g = color_value >> 7;

            color_value = (s32)tile->b * point->brightness;
            tile->b = (color_value / 128);

            ((Row_818F30EC_S_800248EC_2 *)tile)->unk_03 = 2;
            tile->code = 0x6A;
            ((GpuLinkTag *)&tile->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            ((GpuLinkTag *)&scratch->ot[scratch->index])->addr = (u32)tile;

            draw_mode = scratch->cursor;
            scratch->cursor = draw_mode + 1;
            draw_page = GetTPage(0, 1, 0, 0);
            SetDrawMode(draw_mode, 0, 0, (u16)draw_page, 0);

            ((GpuLinkTag *)&draw_mode->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            ((GpuLinkTag *)&scratch->ot[scratch->index])->addr = (u32)((u32)draw_mode);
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
    final_render_ctx->packetCursor = scratch->cursor;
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
