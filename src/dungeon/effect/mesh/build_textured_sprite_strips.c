#include "dungeon/effect.h"
#include "dungeon/effect/sprite.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/memory.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
/* Textured strip rendering, shaded particles, timed fades, and a traveling effect sequence. */
#include "shared/object_node.h"
#include "dungeon/effect/mesh/build_textured_sprite_strips.h"
#include "shared/object_flags.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "sdk/memory.h"
void (*const dungeon_1924800_entry)(TravelingSpellBody *, ObjectPosition *, SpriteFrameState *) = update_traveling_strip_effect;
const u16 strip_texture_rect[4] = {832,256,96,84};
const u16 strip_small_texture_rect[4] = {832,340,4,4};
const s16 strip_direction_steps[8][2] = {{32,0},{32,32},{0,32},{-32,32},{-32,0},{-32,-32},{0,-32},{32,-32}};


/* Apply a chance-based effect that halves the entity counter and reports the result. */
void try_halve_actor_counter(u8 *entity, s32 chance, void *unused_context) {
    s32 roll;
    void *effect_result;
    s32 chance_value;
    s32 removed_count;
    s32 roll_remainder;
    s32 passes_chance;
    u8 *effect_input;

    if (try_trigger_target_record_effect(entity, 2, unused_context) != 0) {
        return;
    }

    roll = generate_random_value() & 0xffff;
    if (entity[3] != 0) {
        roll_remainder = roll % entity[3];   /* Both remainder paths rejoin before the chance comparison. */
    } else {
        roll_remainder = 0;
    }
    chance_value = chance & 0xff;
    passes_chance = roll_remainder < (chance_value << 5);
    effect_input = (u8 *)roll;
    if (!passes_chance) {
        effect_input = entity;
        if (chance_value != 0xff) {
            adjust_source_value_and_finalize(effect_input, counter_halve_failed_message);
            create_actor_value_popup(0x53, entity, -1, 1);
            return;
        }
    }
    if (entity[0x27] >= 2) {
        removed_count = (entity[0x27] + 1) >> 1;
        entity[0x27] -= removed_count;
        {
            void *message_arg;
            s32 format_code;
            void *result_arg;

            message_arg = get_unused_text_buffer();
            format_code = 8;
            result_arg = message_arg;
            effect_result = result_arg;
            message_arg = write_text_byte_and_advance(format_code, result_arg);
            message_arg = append_entity_display_text(entity, message_arg);
            message_arg = expand_text_control_codes(counter_halved_message, message_arg);
            clear_byte_and_advance(message_arg);
        }
        display_text_with_fullwidth_adjustment(effect_result);
        create_actor_value_popup(0x53, entity, removed_count, 1);   /* The original shares the result popup call with the unchanged-value path. */
        return;
    }

    effect_input = entity;
    adjust_source_value_and_finalize(effect_input, counter_halve_failed_message);
    create_actor_value_popup(0x53, entity, -1, 1);
}
/* cfail-repair: tf7-phase1-cache-v3 */

/* Build textured sprite strips and append their packets to the ordering table. */
void build_textured_sprite_strips(void *screen_pos, TravelingSpriteEffectBody *sprite, u32 *ordering_table, s32 draw_mode) {
    u16 saved_draw_mode;
    s32 callback_position;
    s32 matrix_arg;
    s32 origin_byte;
    s32 restore_mode;
    s32 angle_bias;
    Blk40 *row_quad;
    GpuContext *render_state;
    void *callback_sprite;
    s32 callback_param;
    void *callback_frame;
    void *callback_data;
    s16 strip_bottom;
    u16 base_tpage;
    FnPtr draw_callback;
    Blk40 *first_quad;
    u32 *mode_link;
    u32 *right_row_link;
    u32 *restore_link;
    u32 *first_link;
    u32 *second_link;
    u32 *left_row_link;
    u8 *restore_packet;
    S_func_81904990_7 *packet;
    s32 row_v_offset;
    s32 first_addr;
    s32 second_addr;
    s32 left_row_addr;
    s32 right_row_addr;
    s32 mode_bits;
    s32 u_end;
    s32 v_end;
    s32 wrapped_v_offset;
    s32 row_index;
    u16 angle_or_pivot;
    u32 clut_override;
    u16 tpage_offset;
    u8 prim_code;
    u8 right_u;
    u8 bottom_v;
    SpriteFrameState *frame;
    S_func_81904990_3 *frame_header;
    S_func_81904990_6 *setup_arg;
    MATRIX *view_matrix;
    s16 quad_words;
    s32 tail_value;
    s32 tail_uv;
    s32 addr_mask;
    s32 length_mask;
    SpriteQuadScratch *scratch;
    GameWork *state_page;

    setup_arg = screen_pos;
    frame = NODE_HEADER(sprite)->sprite;
    {
        void **state_ptr;
        state_page = &g_game_work;
        state_ptr = (void **)state_page;
        callback_position = *(s32 *)((u8 *)sprite - 0x18);
        render_state = *state_ptr;
    }
    frame_header = frame->source;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    packet = render_state->packetCursor;
    scratch->ordering_table = ordering_table;
    scratch->sort_depth = 0;
    scratch->screen_origin.x = (s16) (setup_arg->unk_00 - 0xA0);
    scratch->screen_origin.y = setup_arg->unk_02 - 0x78;
    saved_draw_mode = (u16) draw_mode;
    mode_bits = draw_mode << 0x10;
    matrix_arg = 0;
    if (mode_bits != 0) {
        SetPriority(packet, 0, 0);
        {
            s32 link_mask = 0xFFFFFF;
            matrix_arg = 0xFF000000;
            packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & 0xFF000000) | (*scratch->ordering_table & link_mask);
        }
        mode_link = scratch->ordering_table;
        setup_arg = (void *) ((s32) packet & 0xFFFFFF);
        packet = (S_func_81904990_7 *)((u8 *)packet + 12);
        *mode_link = (*mode_link & 0xFF000000) | (s32) setup_arg;
    }
    quad_words = 9;
    addr_mask = 0xFFFFFF;
    length_mask = 0xFF000000;
    view_matrix = &effect_view_matrix;
    view_matrix->t[2] = (s32) state_page->view.projection_distance;
    PushMatrix((s32) setup_arg, matrix_arg);
    {
        s32 view_x;
        s32 view_y;
        s32 view_z;
        view_x = state_page->view.camera_rotation.parts.camera_rotation_x;
        view_y = state_page->view.camera_rotation.parts.camera_rotation_y;
        view_z = state_page->view.camera_rotation.parts.viewAngle;
        scratch->input.vx = view_x;
        scratch->input.vy = view_y;
        scratch->input.vz = view_z;
    }
    scratch->angles.vx = (u16) frame->angle_x;
    scratch->angles.vz = (s16) (frame->angle_z - (u16) scratch->input.vy);
    angle_or_pivot = (((u16) scratch->input.vz + 0x100) & 0x1FF);
    angle_bias = frame->angle_y - 0x100;
    scratch->angles.vy = angle_or_pivot + angle_bias;
    {
        s32 pivot_x;
        s32 pivot_y;
        pivot_x = frame->offset_x;
        scratch->matrix_D0.t[0] = pivot_x;
        scratch->extent_x = pivot_x;
        pivot_y = frame->offset_y;
        scratch->matrix_D0.t[1] = pivot_y;
        scratch->extent_y = pivot_y;
    }
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    {
        s32 scale_x;
        s32 scale_y;
        scale_x = frame->scale_x;
        scratch->input.vx = scale_x;
        scale_y = frame->scale_y;
        scratch->input.vz = (s32)0x1000;
        scratch->input.vy = scale_y;
    }
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = frame->flags;
    for (;;) {
        if (!(frame_header->unk_00 & 0x20)) {
            scratch->uv_u_start = (s32) frame_header->unk_08.as_u8_08;
            scratch->uv_v_start = (s32) frame_header->unk_08.as_u8_09.unk_09;
            scratch->uv_u_extent = (s32) frame_header->unk_08.as_u8_0A.unk_0A;
            scratch->uv_v_extent = (s32) frame_header->unk_08.as_u8_0B.unk_0B;
            {
                s16 edge;
                if ((frame_header->unk_00 ^ scratch->sprite_flags) & 1) {
                    edge = -(s8)frame_header->unk_02 - scratch->extent_x;
                    scratch->vertices[2].vx = edge;
                    scratch->vertices[0].vx = edge;
                    edge -= scratch->uv_u_extent;
                    scratch->vertices[3].vx = edge;
                    scratch->vertices[1].vx = edge;
                } else {
                    edge = (s8)frame_header->unk_02 - scratch->extent_x;
                    scratch->vertices[2].vx = edge;
                    scratch->vertices[0].vx = edge;
                    edge +=  scratch->uv_u_extent;
                    scratch->vertices[3].vx = edge;
                    scratch->vertices[1].vx = edge;
                }
            }
            {
                s16 edge;
                if ((frame_header->unk_00 ^ scratch->sprite_flags) & 2) {
                    edge = -(s8)frame_header->unk_03 - scratch->extent_y;
                    scratch->vertices[1].vy = edge;
                    scratch->vertices[0].vy = edge;
                    edge -= scratch->uv_v_extent;
                    scratch->vertices[3].vy = edge;
                    scratch->vertices[2].vy = edge;
                } else {
                    edge = (s8)frame_header->unk_03 - scratch->extent_y;
                    scratch->vertices[1].vy = edge;
                    scratch->vertices[0].vy = edge;
                    edge +=  scratch->uv_v_extent;
                    scratch->vertices[3].vy = edge;
                    scratch->vertices[2].vy = edge;
                }
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                &scratch->projected_vertices[0].x, &scratch->projected_vertices[1].x, &scratch->projected_vertices[2].x, &scratch->projected_vertices[3].x,
                &scratch->depth_cue, &scratch->gte_flag);
            packet->unk_08 = scratch->projected_vertices[0].x + scratch->screen_origin.x;
            packet->unk_0A = (s16) (scratch->projected_vertices[0].y + scratch->screen_origin.y);
            packet->unk_10 = (scratch->projected_vertices[1].x + scratch->screen_origin.x);
            packet->unk_12 = (s16) (scratch->projected_vertices[1].y + scratch->screen_origin.y);
            packet->unk_18 = (scratch->projected_vertices[2].x + scratch->screen_origin.x);
            packet->unk_1A = (s16) (scratch->projected_vertices[2].y + scratch->screen_origin.y);
            packet->unk_20 = scratch->projected_vertices[3].x + scratch->screen_origin.x;
            packet->unk_22 = (s16) (scratch->projected_vertices[3].y + scratch->screen_origin.y);
            packet->unk_00.as_s8_03.unk_03 = quad_words;
            {
                s32 width = scratch->uv_u_extent;
                s32 u_start = scratch->uv_u_start;
                width = width - 1;
                {
                    s32 last_u = width + u_start;
                    u_end = last_u;
                }
            }
            scratch->uv_u_extent = u_end;
            if (u_end & 0x100) {
                scratch->uv_u_extent = u_end - 1;
            }
            {
                s32 height = scratch->uv_v_extent;
                s32 v_start = scratch->uv_v_start;
                height = height - 1;
                {
                    s32 last_v = height + v_start;
                    v_end = last_v;
                }
            }
            scratch->uv_v_extent = v_end;
            if (v_end & 0x100) {
                scratch->uv_v_extent = v_end - 1;
            }
            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;
            clut_override = frame->clut;
            {
                s32 clut_value;

                if (clut_override != 0) {
                    if (scratch->sprite_flags & 0x100) {
                        packet->unk_0E = clut_override;
                    } else {
                        clut_value = clut_override + frame_header->unk_06;
                        packet->unk_0E = clut_value;
                    }
                } else {
                    clut_value = (u16) frame_header->unk_06;
                    packet->unk_0E = clut_value;
                }
            }
            packet->unk_0C.as_s16_0C = (s16) ((u16) scratch->uv_v_start + (u16) scratch->uv_u_start);
            packet->unk_14.as_s16_14 = (s16) ((u16) scratch->uv_v_start +  scratch->uv_u_extent);
            tpage_offset = frame->tpage_abr;
            {
                u16 tpage_value;

                if (tpage_offset != 0) {
                    base_tpage = frame_header->unk_04 & 0xFF9F;
                    tpage_value = tpage_offset + base_tpage;
                } else {
                    tpage_value = (u16) frame_header->unk_04;
                }
                packet->unk_16 = tpage_value;
            }
            packet->unk_1C.as_s16_1C = (s16) ((u16) scratch->uv_v_extent | (u16) scratch->uv_u_start);
            packet->unk_24.as_s16_24 = (s16) ((u16) scratch->uv_v_extent | (u16) scratch->uv_u_extent);
            if (packet->unk_08 > packet->unk_20) {
                right_u = (u8) packet->unk_24.as_s16_24;
                packet->unk_24.as_u8_24 = (u8) (right_u + 0xFF);
                packet->unk_14.as_u8_14 = right_u;
            }
            if (packet->unk_0A > packet->unk_22) {
                bottom_v = packet->unk_24.as_u8_25.unk_25;
                packet->unk_24.as_u8_25.unk_25 = (u8) (bottom_v + 0xFF);
                packet->unk_1C.as_u8_1D.unk_1D = bottom_v;
            }
            prim_code = frame_header->unk_01;
            frame->color.c.code = prim_code;
            tpage_offset = scratch->sprite_flags;
            if (tpage_offset & 8) {
                origin_byte = tpage_offset & 4;
                if (origin_byte != 0) {
                    origin_byte = prim_code | 2;
                } else {
                    origin_byte = prim_code & 0xFD;
                }
                frame->color.c.code = origin_byte;
            }
            first_quad = (Blk40 *)packet;
            packet->unk_04 = frame->color.word;
            sprite->strip_top = (u16) packet->unk_0A;
            strip_bottom = (u16) packet->unk_0A + sprite->slot_offset[0];
            packet->unk_22 = strip_bottom;
            packet->unk_1A = strip_bottom;
            first_addr = (s32) packet & addr_mask;
            packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & length_mask) | (*scratch->ordering_table & addr_mask);
            first_link = scratch->ordering_table;
            packet = (S_func_81904990_7 *)((u8 *)packet + 40);
            *first_link = (*first_link & length_mask) | first_addr;
            packet->unk_00.as_s8_03.unk_03 = quad_words;

            *(Blk40 *)packet = *first_quad;
            row_index = 1;
            wrapped_v_offset = -0x30;
            second_addr = (s32) packet & addr_mask;
            packet->unk_08 = packet->unk_08 + 0x40;
            packet->unk_10 = (packet->unk_10 + 0x40);
            packet->unk_18 = (packet->unk_18 + 0x40);
            packet->unk_20 = packet->unk_20 + 0x40;
            packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & length_mask) | (*scratch->ordering_table & addr_mask);
            second_link = scratch->ordering_table;
            packet = (S_func_81904990_7 *)((u8 *)packet + 40);
            *second_link = (*second_link & length_mask) | second_addr;
            do {
            packet->unk_00.as_s8_03.unk_03 = quad_words;
            *(Blk40 *)packet = *first_quad;
            packet->unk_0A = (s16) (sprite->strip_top + sprite->slot_offset[row_index - 1]);
            packet->unk_12 = (s16) (sprite->strip_top + sprite->slot_offset[row_index - 1]);
            packet->unk_1A = (s16) (sprite->strip_top + sprite->slot_offset[row_index]);
            packet->unk_22 = (s16) (sprite->strip_top + sprite->slot_offset[row_index]);
            row_v_offset = row_index * 0x10;
            if (row_index < 4) {
                tail_value = packet->unk_0C.as_u8_0D.unk_0D;
                tail_uv = packet->unk_14.as_u8_15.unk_15;
                tail_value = tail_value + row_v_offset;
                packet->unk_0C.as_u8_0D.unk_0D = (u8) tail_value;
                tail_value = packet->unk_1C.as_u8_1D.unk_1D;
                tail_uv = tail_uv + row_v_offset;
                packet->unk_14.as_u8_15.unk_15 = (u8) tail_uv;
                tail_uv = packet->unk_24.as_u8_25.unk_25;
                tail_value = tail_value + row_v_offset;
                tail_uv = tail_uv + row_v_offset;
                packet->unk_1C.as_u8_1D.unk_1D = (u8) tail_value;
                packet->unk_24.as_u8_25.unk_25 = (u8) tail_uv;
            } else {
                tail_value = packet->unk_0C.as_u8_0D.unk_0D;
                tail_uv = packet->unk_14.as_u8_15.unk_15;
                tail_value = tail_value + wrapped_v_offset;
                packet->unk_0C.as_u8_0D.unk_0D = (u8) tail_value;
                tail_value = packet->unk_1C.as_u8_1D.unk_1D;
                tail_uv = tail_uv + wrapped_v_offset;
                packet->unk_14.as_u8_15.unk_15 = (u8) tail_uv;
                tail_uv = packet->unk_24.as_u8_25.unk_25;
                tail_value = tail_value + wrapped_v_offset;
                tail_uv = tail_uv + wrapped_v_offset;
                packet->unk_1C.as_u8_1D.unk_1D = (u8) tail_value;
                packet->unk_24.as_u8_25.unk_25 = (u8) tail_uv;
            }
            row_quad = (Blk40 *)packet;
            left_row_addr = (s32) packet & addr_mask;
            packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & length_mask) | (*scratch->ordering_table & addr_mask);
            left_row_link = scratch->ordering_table;
            packet = (S_func_81904990_7 *)((u8 *)packet + 40);
            *left_row_link = (*left_row_link & length_mask) | left_row_addr;
            packet->unk_00.as_s8_03.unk_03 = quad_words;
            *(Blk40 *)packet = *row_quad;
            wrapped_v_offset += 0x10;
            row_index += 1;
            right_row_addr = (s32) packet & addr_mask;
            packet->unk_08 =
                (u16) (packet->unk_08 + 0x40);
            packet->unk_10 =
                (packet->unk_10 + 0x40);
            packet->unk_18 =
                (packet->unk_18 + 0x40);
            packet->unk_20 =
                (u16) (packet->unk_20 + 0x40);
            packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & length_mask) | (*scratch->ordering_table & addr_mask);
            right_row_link = scratch->ordering_table;
            *right_row_link = (*right_row_link & length_mask) | right_row_addr;
            packet = (S_func_81904990_7 *)((u8 *)packet + 40);
            } while (row_index < 8);
        } else {
            draw_callback = frame_header->unk_08.as_FnPtr_08;
            if (draw_callback != NULL) {
                callback_sprite = sprite;
                callback_frame = frame;
                callback_param = callback_position;
                callback_data = frame_header;
                packet = (S_func_81904990_7 *)draw_callback(callback_sprite, callback_param, callback_frame, callback_data,
                    (u8 *)packet);
            }
        }
        if ((s8) frame_header->unk_00 < 0) {
            break;
        }
        frame_header++;
    }
    restore_mode = saved_draw_mode << 0x10;

    restore_packet = (u8 *)packet;
    if (restore_mode != 0) {
        SetPriority(restore_packet, 0, 1);
        packet->unk_00.as_s32_00 = (packet->unk_00.as_s32_00 & 0xFF000000) | (*scratch->ordering_table & 0xFFFFFF);
        restore_link = scratch->ordering_table;
        restore_packet = (u8 *) ((s32) packet & 0xFFFFFF);
        packet = (S_func_81904990_7 *)((u8 *)packet + 12);
        *restore_link = (*restore_link & 0xFF000000) | (s32) restore_packet;
    }
    PopMatrix((s32) restore_packet);
    {
        GameWork *state_slot = state_page;
        u64 state_bits = *(u64 *)state_slot;
        GpuContext *final_state = (GpuContext *)(u32)state_bits;
        final_state->packetCursor = packet;
    }
}

/*
 * Draws at a page-adjusted position with clipping commands and an optional black rectangle.
 * Keeping the page pointer live across setup and spelling the sign extension as one expression
 * reproduce the retail allocation and call-argument order.
 *
 * Screen position: x, then y (a page-relative row).
 *
 * Clip/fill rectangle: origin, then the size word copied verbatim.
 *
 * Link packet: tag word (next address + length), then payload.
 */
void draw_clipped_sprite_strips(TravelingSpriteEffectBody *draw_data, ScreenRect *clip_rect, StripScreenPoint *screen_pos, u16 clear_rect, s16 draw_param)
{
    u16 draw_pos[2];
    u16 clear_enabled;
    s32 draw_y;
    s32 rect_y;
    u8 *clip_packet;
    GameWork *page_ptr;
    s16 saved_param;
    u32 tag_mask;
    u32 *order_table;
    GpuContext *draw_page;
    GpuContext *packet_page;
    s16 offset_y;
    void *call_pos;
    TravelingSpriteEffectBody *call_data;
    u32 *call_order_table;
    s32 call_param;

    draw_page = g_game_work.draw_buffer;
    clip_packet = draw_page->packetCursor;
    offset_y = draw_page != upper_draw_context;
    draw_page->packetCursor = clip_packet + 0xC;
    saved_param = draw_param;
    clear_enabled = clear_rect;
    page_ptr = &g_game_work;
    SetDrawArea(clip_packet, &g_game_work.draw_buffer->draw.clip);
    tag_mask = 0xFF000000U;

    *(u32 *)clip_packet = (*(u32 *)clip_packet & tag_mask) |
                            (draw_page->orderTag[528] & 0x00FFFFFFU);
    draw_page->orderTag[528] = (draw_page->orderTag[528] & tag_mask) |
                             ((u32)clip_packet & 0x00FFFFFFU);

    draw_pos[0] = screen_pos->x;
    draw_y = screen_pos->y;
    order_table = &draw_page->orderTag[528];
    if (offset_y != 0) {
        draw_y -= 0xE0;
    }
    call_pos = draw_pos;
    call_param = (s32)((u32)saved_param << 16) >> 16;
    call_order_table = order_table;
    call_data = draw_data;
    draw_pos[1] = draw_y;
    build_textured_sprite_strips(call_pos, call_data, call_order_table, call_param);

    if (clear_enabled != 0) {
        SpriteClipFillPacket *fill_packet;

        packet_page = g_game_work.draw_buffer;
        fill_packet = packet_page->packetCursor;
        packet_page->packetCursor = fill_packet + 1;
        fill_packet->command = 0x60000000;
        fill_packet->tag.len = 3;
        fill_packet->x = clip_rect->x;
        rect_y = clip_rect->y;
        if (offset_y != 0) {
            rect_y -= 0xE0;
        }
        fill_packet->y = rect_y;
        fill_packet->size = clip_rect->size;
        fill_packet->tag.addr = *order_table;
        *order_table = (*order_table & tag_mask) |
                            ((u32)fill_packet & 0x00FFFFFFU);
    }

    packet_page = page_ptr->draw_buffer;
    clip_packet = packet_page->packetCursor;
    packet_page->packetCursor = clip_packet + 0xC;
    SetDrawArea(clip_packet, clip_rect);
    *(u32 *)clip_packet = (*(u32 *)clip_packet & 0xFF000000U) |
                            (*order_table & 0x00FFFFFFU);
    *order_table = (*order_table & 0xFF000000U) |
                        ((u32)clip_packet & 0x00FFFFFFU);
}
#include "shared/entity.h"

/* Retail 81905564 (draw_linked_brightness_points): projects each linked point and queues a brightness-scaled shaded tile
 * followed by a draw-mode packet for it. */
s32 draw_linked_brightness_points(PointRecord *first_point, ObjectPosition *first_position)
{
    PointRecord *point = first_point;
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
        scratch->x = (u16)position->x.w.i;
        scratch->y = (u16)position->y.w.i;
        scratch->z = (u16)position->z.w.i;
        scratch->cursor = tile + 1;
        scratch->index = RotTransPers(scratch, &tile->data,
                                       &scratch->xy, &scratch->depth);

        if (scratch->index < 0x1E0U) {
            *(u32 *)&tile->r = point->color;

            color_value = (s32)tile->r * point->brightness;
            if (color_value < 0) {
                color_value += 0xFF;
            }
            tile->r = color_value >> 8;

            color_value = (s32)tile->g * point->brightness;
            if (color_value < 0) {
                color_value += 0xFF;
            }
            tile->g = color_value >> 8;

            color_value = (s32)tile->b * point->brightness;
            if (color_value < 0) {
                color_value += 0xFF;
            }
            tile->b = color_value >> 8;

            ((GpuLinkTag *)&tile->tag)->len = 2;
            tile->code = 0x6A;
            ((GpuLinkTag *)&tile->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            ((GpuLinkTag *)&scratch->ot[scratch->index])->addr = (u32)tile;

            draw_mode = scratch->cursor;
            scratch->cursor = draw_mode + 1;
            draw_page = GetTPage(0, 1, 0, 0);
            SetDrawMode(draw_mode, 0, 0, (u16)draw_page, 0);

            ((GpuLinkTag *)&draw_mode->tag)->addr = ((GpuLinkTag *)&scratch->ot[scratch->index])->addr;
            ((GpuLinkTag *)&scratch->ot[scratch->index])->addr = (u32)draw_mode;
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

/* Raises the point toward the terrain height and retires it as its brightness fades. */
void raise_effect_to_height_limit(PointRecord *object, ObjectPosition *source)
{
    u16 x;
    u16 y;
    u16 z;
    u16 probe_z;
    s32 height_limit;
    s32 random_value;

    z = (u16)source->z.w.i;
    x = (u16)source->x.w.i;
    y = (u16)source->y.w.i;
    probe_z = z + 2;
    traveling_strip_effect_updated[0] = 1;
    height_limit = (s16)sample_terrain_surface_height(x, y, (s16)probe_z);
    if ((s16)(u16)source->z.w.i < height_limit) {
        random_value = rand();
        source->z.v += 0x20000 + (random_value & 0xFFF);
    }

    object->brightness -= 8;
    if (object->brightness <= 0) {
        NODE_HEADER(object)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Retail 81905880 (spawn_jittered_rising_tile_effect): spawn an effect object under the parent node, placed at the parent's
 * position plus a random jitter (0..31 per axis) and the given offsets (minus half the jitter range). */
void spawn_jittered_rising_tile_effect(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x,
                   s16 offset_y, s16 offset_z) {
    ObjectNodeHeader *source_obj = parent;
    u32 saved_field_28 = field_28;
    s16 saved_field_52 = field_52;
    ObjectNodeHeader *spawned;
    PointRecord *fields;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = allocate_list_node(0x211, &source_obj->next);
    if (spawned != 0) {
        spawned->update_callback = raise_effect_to_height_limit;
        jitter_x = rand() & 0x1F;
        position_x = source_obj->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 0x10;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = source_obj->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 0x10;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = source_obj->position->z.w.i;
        fields = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 0x10;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        fields->direction = field_34;
        fields->brightness = saved_field_52;
        register_node(spawned, draw_linked_brightness_points);
        fields->color = saved_field_28;
    }
}

   /* Update eight animation slots and mark completion when the countdown expires. */
void update_effect_animation_slots(TravelingSpriteEffectBody *anim_state)
{
    s16 next_phase;
    s32 slot_index;
    u16 ticks_left;
    u16 phase;
    s32 offset;
    s32 offset_delta;

    ticks_left = anim_state->timer;
    traveling_strip_effect_updated[0] = 1;
    anim_state->timer = ticks_left - 1;
    for (slot_index = 1; slot_index < 9; slot_index++) {
        anim_state->slot_offset[slot_index - 1] = slot_index * 0x10;
    }

    slot_index = 1;
    while (slot_index < 9) {
        offset_delta = rsin(anim_state->slot_phase[slot_index - 1]) >> 9;
        offset = anim_state->slot_offset[slot_index - 1];
        phase = (u16)anim_state->slot_phase[slot_index - 1];
        offset += offset_delta;
        next_phase = phase + 0x50;
        anim_state->slot_phase[slot_index - 1] = next_phase;
        anim_state->slot_offset[slot_index - 1] = offset;
        if (next_phase >= 0x1001) {
            s16 wrapped_phase;

            wrapped_phase = phase - 0xFB0;
            anim_state->slot_phase[slot_index - 1] = wrapped_phase;
        }
        slot_index += 1;
    }

    if ((s16)anim_state->timer <= 0) {
        NODE_HEADER(anim_state)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}

/*
 * Decrement the record counter and set completion flags when it reaches zero.
 *
 * Effect record: the object header precedes it.
 */
void tick_strip_effect_countdown(StripCountdownBody *record)
{
    u16 counter;

    counter = record->counter;
    traveling_strip_effect_updated[0] = 1;
    counter--;
    record->counter = counter;
    if ((counter << 16) <= 0) {
        NODE_HEADER(record)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Updates a timed brightness pulse and clears the linked object flag on completion. */
void update_effect_brightness_pulse(TravelingSpriteEffectBody *effect, void *unused, SpriteFrameState *target)
{
    ActorRecord *object;
    SpriteFrameState *linked_sprite;
    s16 timer;
    s32 intensity;
    s32 global_flags;
    u16 linked_flags;

    object = effect->target;
    traveling_strip_effect_updated[0] = 1;
    if ((u32)(object->species - 0x33) < 4U) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    effect->timer -= 1;
    linked_sprite = NODE_HEADER(effect->target)->sprite;
    target->flags &= 0xFF7F;
    linked_sprite->flags |= 0x80;

    timer = (s16)effect->timer;
    if (timer < 20) {
        intensity = ((20 - timer) * 96) / 20 + 32;
        target->color.c.r = intensity;
        target->color.c.g = intensity;
        target->color.c.b = intensity;
    } else if (timer < 40) {
        intensity = ((timer - 20) * 96) / 20 + 32;
        target->color.c.r = intensity;
        target->color.c.g = intensity;
        target->color.c.b = intensity;
    }

    if ((s16)effect->timer <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags;
        linked_flags = linked_sprite->flags;
        global_flags |= 0x8000;
        linked_flags &= 0xFF7F;
        object_flag_block.flags = global_flags;
        linked_sprite->flags = linked_flags;
    }
}

/* Builds an inverted pixel mask and updates a timed fade effect. */
void update_inverted_mask_strip_effect(TravelingSpriteEffectBody *context, void *unused, SpriteFrameState *effect_data) {
    Box image_rect;
    Box mask_rect;
    StripScreenPoint center;
    s32 state;
    s32 tile_column;
    s32 tile_row;
    s32 tile_x;
    s32 mask_x;
    s32 tile_y;
    u16 mask_pixel;
    s16 frame;
    s32 pixel_index;
    s32 one;
    s32 image_width;
    u16 *pixel;
    u8 *pixel_page;
    Box *rect_template;

    rect_template = (void *)&strip_texture_rect;
    image_rect = *rect_template;
    rect_template = (Box *)((u8 *)&strip_small_texture_rect);
    mask_rect = *rect_template;
    state = context->state;
    traveling_strip_effect_updated[0] = 1;

    switch (state) {
    case 0:
        tile_column = 0;
        pixel_page = (u8 *)0x80020000;
        mask_pixel = -1;
        tile_x = 0x340;
        do {
            tile_row = 0;
            mask_x = tile_x;
            tile_y = 0x154;
            do {
                mask_rect.w = 0x18;
                mask_rect.x = mask_x;
                mask_rect.y = tile_y;
                mask_rect.h = 0x15;
                StoreImage(&mask_rect, pixel_page + 0x6820);
                do {
                } while (DrawSync(1) != 0);
                pixel = (u16 *)(pixel_page + 0x6820);
                pixel_index = 0;
                do {
                    if (*pixel == 0) {
                        *pixel = mask_pixel;
                    } else {
                        *pixel = 0;
                    }
                    pixel_index += 1;
                    pixel += 1;
                } while (pixel_index < 0x1f8);
                LoadImage(&mask_rect, pixel_page + 0x6820);
                tile_row += 1;
                tile_y += 0x15;
            } while (tile_row < 4);
            tile_column += 1;
            tile_x += 0x18;
        } while (tile_column < 4);
        context->state = (u16)context->state + 1;
        effect_data->flags &= 0xff7f;

    case 1:
        image_width = 0x60;
        mask_rect.x = 0x340;
        mask_rect.y = 0x100;
        mask_rect.w = image_width;
        mask_rect.h = 0x54;
        center.x = 0x370;
        center.y = 0x148;
        one = 1;
        draw_transformed_sprite_with_clip_rect(context->mask_child, &mask_rect, &center, 0, one);
        image_rect.x = 0x340;
        image_rect.y = 0x100;
        image_rect.w = 0x60;
        image_rect.h = 0x54;
        center.x = 0x370;
        center.y = 0x12a;
        draw_clipped_sprite_strips(context->strip_child, &image_rect, &center, one, one);
        frame = (s16)context->timer;
        if (frame < 0x15) {
            effect_data->color.c.b = (frame << 7) / 20;
            effect_data->color.c.g = ((s16)context->timer << 7) / 20;
            effect_data->color.c.r = ((s16)context->timer << 7) / 20;
        }
        if ((s16)context->timer >= 0x51) {
            effect_data->color.c.b = ((0x64 - (s16)context->timer) << 7) / 20;
            effect_data->color.c.g = ((0x64 - (s16)context->timer) << 7) / 20;
            effect_data->color.c.r = ((0x64 - (s16)context->timer) << 7) / 20;
        }
        frame = (u16)(s16)context->timer + 1;
        context->timer = frame;
        if (frame >= 0x65) {
            context->timer = 0;
            context->state = (u16)context->state + 1;
            context->parent->burst_done = one;
            NODE_HEADER(context)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    if ((u32)(context->target->species - 0x33) < 4U) {
        effect_data->flags |= 0x80;
    }
    return;
}

/* Updates a traveling effect, its target animation, and its cleanup state. */
void update_traveling_strip_effect(TravelingSpellBody *effect, ObjectPosition *motion, SpriteFrameState *render)
{
    SpriteFrameState *target_render;
    TravelingStripWorkspace work;
    s32 index;
    s32 result;
    s32 random_bits;
    s32 state;
    u8 kind_or_shade;
    RECT *tex_rect;
    u8 *rect_template = strip_texture_rect;

    ActorRecord *owner;
    ObjectNodeHeader *owner_object;
    ObjectPosition *owner_motion;
    owner = effect->effect.caster;
    memcpy(&work.clip, rect_template, sizeof(work.clip));
    *(Copy32 *)work.direction_steps = *(Copy32 *)strip_direction_steps;
    state = effect->effect.phase;
    owner_object = NODE_HEADER(owner);
    owner_motion = owner_object->position;

    switch (state) {
        void *effect_object;
        ObjectPosition *target_motion_m;
    case 0:
        render->color.word = 0x00808080;
        memcpy(&effect->part, D_800267A8, sizeof(effect->part));
        render->source = &effect->part;
        {
            u16 direction = ((u16)owner->facing >> 9) & 7;
            traveling_strip_effect_updated[0] = 1;
            effect->direction = (s16)direction;
        }
        effect->effect.phase++;

    case 1:
        if (get_sprite_attachment_vector(owner_object->sprite->source,
                                         owner_object->sprite,
                                         &work.attachment, 0) == 0) {
            if ((owner_object->sprite->flags & 0x8000) == 0) {
                return;
            }
        }
        {
            u16 owner_height;

            motion->x.w.i = owner_motion->x.w.i;
            motion->y.w.i = owner_motion->y.w.i;
            owner_height = owner_motion->z.w.i;
            motion->z.w.i = owner_height;
            if ((owner_object->sprite->flags & 0x8000) == 0) {
                motion->x.w.i += work.attachment.x;
                motion->y.w.i += work.attachment.y;
                motion->z.w.i = motion->z.w.i + work.attachment.z;
            } else {
                motion->z.w.i = owner_height - 0x40;
            }
        }
        if ((*effect->effect.context & 0x80) == 0) {
            return;
        }
        if ((effect->flags & 4) == 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            render->tpage_abr = 32;
            render->color.c.b = 128;
            render->color.c.g = 128;
            render->color.c.r = 128;
            render->scale_y = 2000;
            render->scale_x = 2000;
            render->flags |= 0xC;
            effect->flags |= 4;
        }
        {
            ActorRecord *target = owner->target;
            if (target != 0) {
                SpriteFrameState *owner_info;
                s32 tile_distance;

                s32 target_height;

                target_motion_m = NODE_HEADER(target)->position;
                kind_or_shade = target->species;
                target_height = entity_height_offsets[kind_or_shade] + 64;
                effect->target_height = target_motion_m->z.w.i - target_height;
                owner_info = NODE_HEADER(owner)->sprite;
                effect->next_tile_x = owner_info->tile_x +
                    dir_step_x[effect->direction];
                effect->next_tile_y = owner_info->tile_y +
                    dir_step_y[effect->direction];
                {
                    s32 target_tile;

                    random_bits = owner->target_tile_x;
                    target_tile = owner_info->tile_x;
                    if (random_bits == target_tile) {
                        random_bits = owner->target_tile_y;
                        target_tile = owner_info->tile_y;
                        tile_distance = random_bits - target_tile;
                    } else {
                        tile_distance = random_bits - target_tile;
                    }
                }
                if (tile_distance < 0) {
                    tile_distance = -tile_distance;
                }
                effect->flight_ticks = tile_distance * 2 - 1;
            } else {
                u16 owner_height = owner->ground_height;

                effect->flight_ticks = 32;
                effect->target_height = owner_height - 80;
            }
        }
        {
            SignedPair16 *direction_steps = work.direction_steps;
            SignedPair16 *x_step;
            SignedPair16 *y_step;

            x_step = direction_steps + effect->direction;
            motion->velocity_x.v = (s32)x_step->x << 16;
            y_step = direction_steps + effect->direction;
            motion->velocity_y.v = (s32)(u16)y_step->y << 16;
        }
        motion->velocity_z.v =
            (((s32)effect->target_height << 16) - motion->z.v) /
            effect->flight_ticks;
        effect->timer = 0;
        effect->shrinking = 0;
        effect->pulse_ticks = 0;
        effect->pulse_period = 5;
        effect->pulse_step = 200;
        effect->effect.phase++;
        effect->initial_ticks = effect->flight_ticks;
        effect->ticks_squared =
            effect->flight_ticks * effect->flight_ticks;
        return;

    case 2:
        index = 0;
        while (1) {
            random_bits = rand();
            spawn_jittered_rising_tile_effect(NODE_HEADER(effect), effect->direction, 0x00E02020, (random_bits & 0xFF) | 0x80, 0,
                0, 0);
            index++;
            if (index >= 4) {
                break;
            }
        }
        result = check_adjacent_tile_height_clearance(motion->x.w.i, motion->y.w.i,
                               motion->z.w.i, owner->target);
        if ((s16)result == 0) {
            {
                u16 previous_angle = render->angle_z;
                u16 angle = previous_angle + 0x190;
                render->angle_z = angle;
                if (angle >= 0x1001) {
                    render->angle_z = previous_angle - 0xE70;
                }
            }
            if (effect->shrinking == 0) {
                render->scale_x += effect->pulse_step;
                render->scale_y += effect->pulse_step;
            } else {
                render->scale_x -= effect->pulse_step;
                render->scale_y -= effect->pulse_step;
            }
            {
                u16 timer = effect->pulse_ticks + 1;
                effect->pulse_ticks = timer;
                if ((s16)timer >= effect->pulse_period) {
                    effect->pulse_ticks = 0;
                    effect->shrinking = effect->shrinking ^ 1;
                }
            }
            effect->flight_ticks = effect->flight_ticks - 1;
            if (effect->flight_ticks > 0) {
                goto update_coords;
            }
            if (owner->target != 0) {
                effect->effect.phase = 3;
                effect->timer = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                {
                    ActorRecord *target = owner->target;
                    kind_or_shade = target->species;
                    target_render = NODE_HEADER(target)->sprite;
                    if ((u32)(kind_or_shade - 0x33) >= 4) {
                        target_render->flags |= 0x800;
                        ((ActorRecord *)owner->target)->flags14 |= 0x100000;
                    }
                }
                {

                    target_motion_m = NODE_HEADER(owner->target)->position;
                    motion->x.w.i = target_motion_m->x.w.i;
                    motion->y.w.i = target_motion_m->y.w.i;
                }
                motion->z.w.i = effect->target_height;
                return;
            }
        }
        effect->effect.phase = 8;
        effect->timer = 0;
        render->color.c.b = 0;
        render->color.c.g = 0;
        render->color.c.r = 0;
        return;

update_coords:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += (u32)motion->velocity_z.v;
        return;

    case 3:
    {
        {
            u16 previous_angle = render->angle_z;
            u16 angle = previous_angle + 0x190;
            render->angle_z = angle;
            if (angle >= 0x1001) {
                render->angle_z = previous_angle - 0xE70;
            }
        }
        if (effect->shrinking == 0) {
            render->scale_x += effect->pulse_step;
            render->scale_y += effect->pulse_step;
        } else {
            render->scale_x -= effect->pulse_step;
            render->scale_y -= effect->pulse_step;
        }
        {
            u16 timer = effect->pulse_ticks + 1;
            effect->pulse_ticks = timer;
            if ((s16)timer >= effect->pulse_period) {
                effect->pulse_ticks = 0;
                effect->shrinking = effect->shrinking ^ 1;
            }
        }
        {
            s16 frame;
            StripScreenPoint *tex_dest;

            effect->timer = effect->timer + 1;
            frame = effect->timer;
            if (frame == 1) {
                s32 rect_value;
                u16 second_y;
                u16 second_dest_y;
                u16 first_y;
                u16 first_width;
                void *rect_arg;
                void *dest_arg;
                s32 dest_x;
                s32 rect_height;
                s32 rect_x;

                tex_rect = &work.clip;
                rect_arg = tex_rect;
                tex_dest = &work.destination;
                dest_arg = tex_dest;
                rect_x = 832;
                work.clip.x = rect_x;
                first_y = 340;
                work.clip.y = first_y;
                first_width = 96;
                rect_height = 84;
                dest_x = 880;
                work.clip.w = first_width;

                work.clip.h = rect_height;
                work.destination.x = dest_x;
                work.destination.y = 410;
                draw_transformed_sprite_with_clip_rect(owner->target, rect_arg,
                              dest_arg, 1, frame);
                rect_arg = tex_rect;
                dest_arg = tex_dest;
                work.clip.x = rect_x;
                second_y = 424;
                work.clip.y = second_y;
                rect_value = 96;
                work.clip.w = rect_value;
                second_dest_y = 495;
                work.clip.h = rect_height;
                work.destination.x = dest_x;
                work.destination.y = second_dest_y;
                draw_transformed_sprite_with_clip_rect(owner->target, rect_arg,
                              dest_arg, 1, frame);
            }
            if ((s16)effect->timer != 4) {
                return;
            }
        }
        {
            ObjectNodeHeader *upper_effect;
            ObjectNodeHeader *lower_effect;
            ObjectNodeHeader *ring_effect;
            ObjectNodeHeader *control_effect;
            TravelingSpriteEffectBody *child_data;
            SpriteFrameState *child_render;
            ObjectPosition *child_motion;

            upper_effect = allocate_flagged_object_node(0x212);
            if (upper_effect != 0) {
                child_data = NODE_BODY(upper_effect);
                child_data->timer = 120;
                upper_effect->update_callback = tick_strip_effect_countdown;
                register_node(upper_effect, project_sprite_chain);
                child_render = upper_effect->sprite;
                {
                    u16 flags;

                    child_render->flags |= 0xC;
                    child_render->tpage_abr = 64;
                    child_render->depth_bias = 0;
                    flags = child_render->flags;
                    child_render->flags = flags | 0x80;
                }
                child_motion = upper_effect->position;
                child_data->unk_0A = 0;
                child_data->unk_0C = 0;
                {

                    target_motion_m = NODE_HEADER(owner->target)->position;
                    child_motion->x.v = target_motion_m->x.v;
                    child_motion->y.v = target_motion_m->y.v;
                    child_motion->z.v = target_motion_m->z.v;
                }
                child_render = upper_effect->sprite;
                child_render->scale_x = 4100;
                child_render->scale_y = 4100;
                {
                    u8 target_height = entity_height_offsets[((ActorRecord *)owner->target)->species];

                    child_render->color.c.b = 128;
                    child_render->color.c.g = 128;
                    child_render->color.c.r = 128;
                    child_render->offset_y = (-target_height) / 2;
                }
                *(Copy12 *)((u8 *)upper_effect + 0x40) = *(Copy12 *)D_8002676C;
                child_render->source = (u8 *)upper_effect + 0x40;
                ((SpritePartTexture *)child_render->source)->tpage =
                    GetTPage(2, 1, 832, 340);
            }
            lower_effect = allocate_flagged_object_node(0x212);
            if (lower_effect != 0) {
                child_data = NODE_BODY(lower_effect);
                child_data->timer = 140;
                lower_effect->update_callback = update_effect_brightness_pulse;
                register_node(lower_effect, project_sprite_chain);
                child_render = lower_effect->sprite;
                child_render->flags &= 0xFFF3;
                child_render->tpage_abr = 32;
                child_render->flags |= 0x80;
                child_data->owner = owner;
                child_data->target = owner->target;
                child_data->parent = effect;
                child_render->depth_bias = 0;
                child_motion = lower_effect->position;
                child_data->unk_0A = 0;
                child_data->unk_0C = 0;
                {

                    target_motion_m = NODE_HEADER(owner->target)->position;
                    child_motion->x.v = target_motion_m->x.v;
                    child_motion->y.v = target_motion_m->y.v;
                    child_motion->z.v = target_motion_m->z.v;
                }
                child_render = lower_effect->sprite;
                child_render->scale_y = 4096;
                child_render->scale_x = 4096;
                child_render->color.c.b = 128;
                child_render->color.c.g = 128;
                child_render->color.c.r = 128;
                *(Copy12 *)((u8 *)lower_effect + 0x40) = *(Copy12 *)D_80026778;
                child_render->source = (u8 *)lower_effect + 0x40;
                ((SpritePartTexture *)child_render->source)->tpage =
                    GetTPage(2, 1, 832, 424);
            }
            ring_effect = allocate_flagged_object_node(0x212);
            if (ring_effect != 0) {
                child_data = NODE_BODY(ring_effect);
                child_data->timer = 120;
                ring_effect->update_callback = update_effect_animation_slots;
                register_node(ring_effect, project_sprite_chain);
                child_render = ring_effect->sprite;
                {
                    u16 flags;

                    child_render->flags &= 0xFFF3;
                    child_render->tpage_abr = 32;
                    child_render->depth_bias = 0;
                    flags = child_render->flags;
                    child_render->flags = flags | 0x80;
                }
                child_motion = ring_effect->position;
                child_data->unk_0A = 0;
                child_data->unk_0C = 0;
                index = 0;
                {

                    target_motion_m = NODE_HEADER(owner->target)->position;
                    child_motion->x.v = target_motion_m->x.v;
                    child_motion->y.v = target_motion_m->y.v;
                    child_motion->z.v = target_motion_m->z.v;
                }
                child_render = ring_effect->sprite;
                child_render->scale_x = 4096;
                child_render->scale_y = 4096;
                child_render->color.c.b = 128;
                child_render->color.c.g = 128;
                child_render->color.c.r = 128;
                {
                    u8 *descriptor_src = D_80026784;
                    u8 *descriptor_dest = (u8 *)child_data;

                    do {
                        *(Copy12 *)(descriptor_dest + 0x20) = *(Copy12 *)descriptor_src;
                        descriptor_src += 12;
                        descriptor_dest += 12;
                        index++;
                    } while (index < 2);
                }
                {
                    index = 1;
                    do {
                        child_data->slot_phase[index - 1] = index << 9;
                        index++;
                    } while (index < 9);
                }
                child_render->source = (u8 *)child_data + 0x20;
            }
            control_effect = allocate_flagged_object_node(0x212);
            if (control_effect != 0) {
                void *render_template;
                void *control_script;
                void *owner_target;

                child_data = NODE_BODY(control_effect);
                effect_object = control_effect;
                render_template = project_sprite_chain;
                child_data->owner = owner;
                owner_target = owner->target;
                child_data->mask_child = NODE_BODY(upper_effect);
                child_data->strip_child = NODE_BODY(ring_effect);
                child_data->pulse_child = NODE_BODY(lower_effect);
                control_script = update_inverted_mask_strip_effect;
                child_data->parent = effect;
                child_data->target = owner_target;
                control_effect->update_callback = control_script;
                register_node(effect_object, render_template);
                child_render = control_effect->sprite;
                {
                    u16 flags;

                    child_render->flags |= 0xC;
                    child_render->tpage_abr = 32;
                    child_render->depth_bias = 0;
                    flags = child_render->flags;
                    child_render->flags = flags | 0x80;
                }
                child_motion = control_effect->position;
                child_data->unk_0A = 0;
                child_data->unk_0C = 0;
                {

                    target_motion_m = NODE_HEADER(owner->target)->position;
                    child_motion->x.v = target_motion_m->x.v;
                    child_motion->y.v = target_motion_m->y.v;
                    child_motion->z.v = target_motion_m->z.v;
                }
                child_render = control_effect->sprite;
                child_render->scale_y = 4096;
                child_render->scale_x = 4096;
                child_render->color.c.b = 128;
                child_render->color.c.g = 128;
                child_render->color.c.r = 128;
                *(Copy12 *)((u8 *)control_effect + 0x40) = *(Copy12 *)D_80026760;
                child_render->source = (u8 *)control_effect + 0x40;
            }
            if ((s16)effect->timer == 4) {
                effect->effect.phase = 4;
                effect->timer = 0;
                effect->burst_done = 0;
                return;
            }
        }
        return;
    }

    case 4:
        effect->timer++;
        index = 4;
        do {
            index--;
        } while (index >= 0);
        index++;
        {
            u16 previous_angle = render->angle_z;
            u16 angle = previous_angle + 0x190;
            render->angle_z = angle;
            if (angle >= 0x1001) {
                render->angle_z = previous_angle - 0xE70;
            }
        }
        if (effect->shrinking == 0) {
            render->scale_x += effect->pulse_step;
            render->scale_y += effect->pulse_step;
        } else {
            render->scale_x -= effect->pulse_step;
            render->scale_y -= effect->pulse_step;
        }
        {
            u16 timer = effect->pulse_ticks + 1;
            effect->pulse_ticks = timer;
            if ((s16)timer >= effect->pulse_period) {
                effect->pulse_ticks = 0;
                effect->shrinking = effect->shrinking ^ 1;
            }
        }
        if ((u32)(effect->timer - 11) < 20) {
            kind_or_shade = render->color.c.b - 3;
            render->color.c.b = kind_or_shade;
            render->color.c.g = kind_or_shade;
            render->color.c.r = kind_or_shade;
        }
        if ((s16)effect->timer >= 100 && render->color.c.r >= 6) {
            kind_or_shade = render->color.c.b - 4;
            render->color.c.b = kind_or_shade;
            render->color.c.g = kind_or_shade;
            render->color.c.r = kind_or_shade;
        }
        if ((s16)effect->timer >= 120) {
            effect->timer = 0;
            effect->effect.phase++;
        }
        return;

    case 5:
        if (effect->burst_done == 0) {
            return;
        }
        result = 0xFF;
        if (current_spell_effect_variant != result) {
            result = effect->effect.variant;
        }
        try_halve_actor_counter(owner->target, result, owner);

        effect->timer = 0;
        effect->effect.phase++;
        return;

    case 6:
        effect->timer = effect->timer + 1;
        if ((s16)effect->timer < 11) {
            return;
        }
        target_render = NODE_HEADER(owner->target)->sprite;
        target_render->flags &= 0xF7FF;
        ((ActorRecord *)owner->target)->flags14 &= 0xFFEFFFFF;
        ((ActorRecord *)owner->target)->flags1C &= 0xEFFFFFFF;
        target_render->color.c.b = 128;
        target_render->color.c.g = 128;
        target_render->color.c.r = 128;
        effect->effect.phase = 8;
        effect->timer = 30;
        return;

    case 8:
    {
        u16 previous_timer = effect->timer;
        u16 timer = previous_timer + 1;

        effect->timer = timer;
        if ((s16)timer < 31) {
            return;
        }
        {
            s32 active_flag = traveling_strip_effect_updated[0];

            effect->timer = previous_timer;
            if (active_flag == 0) {
                g_dungeon_status.active_actor = 0;
                NODE_HEADER(effect)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            } else {
                traveling_strip_effect_updated[0] = 0;
            }
        }
        return;
    }

    case 7:
    default:
        return;
    }
}
