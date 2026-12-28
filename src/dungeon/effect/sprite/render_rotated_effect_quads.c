/* Rotated sprite scanline rendering and clipping rectangle setup. */
#include "shared/sprite_frame_state.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect/particle/get_a_random_sign_either.h"
#include "dungeon/effect/sprite/render_rotated_effect_quads.h"
#include "shared/game_work.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect.h"
#include "shared/sprite_part_command.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"

/* Projects rotated sprite parts as waving scanline quads and links their packets into the ordering table. */
void render_rotated_effect_quads(SignedPair16 *screen_pos, OrbChildEffect *effect, u32 *ordering_tag, u32 draw_mode)
{
    SpriteQuadPacket quad_copies[2]; /* the projected part quad, then the scanline strip being advanced */
    s16 saved_draw_mode;
    u32 shifted_mode;
    ObjectPosition *callback_arg;
    GameWork *render_state;
    MATRIX *view_matrix;
    s32 texture_word;
    GpuContext *render_context;
    GpuContext *final_context;
    s32 base_rotation;
    s32 row_index;
    s32 clut_offset;
    s32 tpage_offset;
    s16 mirrored_x;
    s16 quad_x;
    s16 mirrored_y;
    s16 quad_y;
    s32 wave_phase;
    SpritePartCallback draw_callback;
    PriorityAndSpriteQuad *change;
    SpriteQuadPacket *packet;
    ObjectPosition *draw_callback_arg;
    s32 view_axis_x;
    s32 view_axis_y;
    s32 view_axis_z;
    u16 screen_y;
    u16 projected_y;
    u32 pivot_x;
    u32 pivot_y;
    s16 next_row_y;
    u8 prim_code;
    u16 draw_flags;
    SpriteQuadScratch *scratch;
    SpritePartCommand *frame;
    SpriteFrameState *sprite;
    sprite = NODE_HEADER(effect)->sprite;
    callback_arg = NODE_HEADER(effect)->position;
    render_context = g_game_work.draw_buffer;
    render_state = &g_game_work;
    frame = sprite->source;
    scratch = SPRITE_SCRATCH;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    packet = render_context->packetCursor;
    change = render_context->packetCursor;
    scratch->ordering_table = ordering_tag;
    scratch->sort_depth = 0;
    scratch->screen_origin.point.x = screen_pos->x - 0xA0;
    scratch->screen_origin.point.y = screen_pos->y - 0x78;
    saved_draw_mode = draw_mode;
    shifted_mode = draw_mode << 0x10;
    if (shifted_mode != 0) {
        SetPriority(&change->priority, 0, 0);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    view_matrix = &effect_view_matrix;
    view_matrix->t[2] = render_state->view.projection_distance;
    PushMatrix();
    view_axis_x = render_state->view.camera_rotation.parts.camera_rotation_x;
    view_axis_y = render_state->view.camera_rotation.parts.camera_rotation_y;
    view_axis_z = render_state->view.camera_rotation.parts.viewAngle;
    scratch->input.vx = view_axis_x;
    scratch->input.vy = view_axis_y;
    scratch->input.vz = view_axis_z;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z - scratch->input.vy;
    base_rotation = sprite->angle_y;
    scratch->angles.vy = (((scratch->input.vz + 0x100) & 0x1FF) - 0x100) + base_rotation;
    pivot_x = sprite->offset_x;
    scratch->matrix_D0.t[0] = pivot_x;
    scratch->extent_x = pivot_x;
    pivot_y = sprite->offset_y;
    scratch->matrix_D0.t[1] = pivot_y;
    scratch->extent_y = pivot_y;
    RotMatrix(&scratch->angles, &scratch->matrix_D0);
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = 0x1000;
    ScaleMatrix(&scratch->matrix_D0, &scratch->input);
    CompMatrix(view_matrix, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);
    scratch->sprite_flags = sprite->flags;
    do {
        if (!(frame->flags & SPRITE_PART_CALLBACK)) {

            scratch->uv_u_start = frame->data.texture.u0;
            scratch->uv_v_start = frame->data.texture.v0;
            scratch->uv_u_extent = frame->data.texture.width;
            scratch->uv_v_extent = frame->data.texture.height;
            if ((frame->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                mirrored_x = (0 - frame->offset_x) - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = mirrored_x;
                mirrored_x = mirrored_x - scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = mirrored_x;
            }
            else {
                quad_x = frame->offset_x - scratch->extent_x;
                scratch->vertices[0].vx = scratch->vertices[2].vx = quad_x;
                quad_x = quad_x + scratch->uv_u_extent;
                scratch->vertices[1].vx = scratch->vertices[3].vx = quad_x;
            }
            if ((frame->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                mirrored_y = (0 - frame->offset_y) - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = mirrored_y;
                mirrored_y = mirrored_y - scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = mirrored_y;
            }
            else {
                quad_y = frame->offset_y - scratch->extent_y;
                scratch->vertices[0].vy = scratch->vertices[1].vy = quad_y;
                quad_y = quad_y + scratch->uv_v_extent;
                scratch->vertices[2].vy = scratch->vertices[3].vy = quad_y;
            }
            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word, &scratch->depth_cue, &scratch->gte_flag);
            packet->xy0.parts.x = (scratch->projected_vertices[0].point.x) + scratch->screen_origin.point.x;
            packet->xy0.parts.y = ((scratch->projected_vertices[0].point.y)
                + scratch->screen_origin.point.y);
            packet->xy1.parts.x = ((scratch->projected_vertices[1].point.x)
                + scratch->screen_origin.point.x);
            packet->xy1.parts.y = ((scratch->projected_vertices[1].point.y)
                + scratch->screen_origin.point.y);
            packet->xy2.parts.x = ((scratch->projected_vertices[2].point.x)
                + scratch->screen_origin.point.x);
            packet->xy2.parts.y = ((scratch->projected_vertices[2].point.y)
                + scratch->screen_origin.point.y);
            packet->xy3.parts.x = ((scratch->projected_vertices[3].point.x)
                + scratch->screen_origin.point.x);
            projected_y = scratch->projected_vertices[3].point.y;
            screen_y = scratch->screen_origin.point.y;
            setlen(packet, GPU_POLY_FT4_LENGTH);
            packet->xy3.parts.y = (projected_y + screen_y);
            scratch->uv_u_extent += scratch->uv_u_start - 1;
            if (scratch->uv_u_extent & 0x100) {
                scratch->uv_u_extent--;
            }
            scratch->uv_v_extent += scratch->uv_v_start - 1;
            if (scratch->uv_v_extent & 0x100) {
                scratch->uv_v_extent--;
            }
            scratch->uv_v_extent <<= 8;
            scratch->uv_v_start <<= 8;
            clut_offset = sprite->clut;
            if (clut_offset != 0) {
                if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                    packet->tex0.halves.attr = clut_offset;
                } else {
                    texture_word = clut_offset + frame->clut;
                    packet->tex0.halves.attr = texture_word;
                }
            }
            else {
                packet->tex0.halves.attr = frame->clut;
            }
            packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
            packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
            tpage_offset = sprite->tpage_abr;
            if (tpage_offset != 0) {
                packet->tex1.halves.attr = tpage_offset + (frame->tpage & ~BLEND_MASK);
            }
            else {
                packet->tex1.halves.attr = frame->tpage;
            }
            packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
            packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;
            if (packet->xy0.parts.x > packet->xy3.parts.x) {
                packet->tex1.bytes.u = packet->tex3.bytes.u--;
            }
            if (packet->xy0.parts.y > packet->xy3.parts.y) {
                packet->tex2.bytes.v = packet->tex3.bytes.v--;
            }
            prim_code = frame->code;
            sprite->color.c.code = prim_code;
            draw_flags = scratch->sprite_flags;
            if (draw_flags & SPRITE_SET_SEMI_TRANS) {
                if (draw_flags & SPRITE_SEMI_TRANS) {
                    sprite->color.c.code = prim_code | GPU_CODE_SEMI_TRANS;
                }
                else {
                    sprite->color.c.code = prim_code & ~GPU_CODE_SEMI_TRANS;
                }
            }
            packet->color.word = sprite->color.word;
            quad_copies[0] = *packet;
            quad_copies[1] = quad_copies[0];
            row_index = 0;
            wave_phase = effect->wave_phase;
            do {

                setlen(packet, GPU_POLY_FT4_LENGTH);
                *packet = quad_copies[0];
                packet->xy0.parts.x += (rsin(wave_phase) * effect->row_amplitudes[row_index]) >> 0x10;
                packet->xy1.parts.x += (rsin(wave_phase) * effect->row_amplitudes[row_index]) >> 0x10;
                wave_phase = wave_phase + effect->row_phase_step;
                if (wave_phase >= 0x1001) {
                    wave_phase -= 0x1000;
                }
                packet->xy2.parts.x += (rsin(wave_phase) * effect->row_amplitudes[row_index]) >> 0x10;
                packet->xy3.parts.x += (rsin(wave_phase) * effect->row_amplitudes[row_index]) >> 0x10;
                packet->xy0.parts.y = quad_copies[1].xy0.parts.y;
                packet->xy1.parts.y = quad_copies[1].xy0.parts.y;
                packet->xy2.parts.y = (quad_copies[1].xy0.parts.y + 1);
                packet->xy3.parts.y = (quad_copies[1].xy0.parts.y + 1);
                packet->tex0.bytes.v = quad_copies[1].tex0.bytes.v;
                packet->tex1.bytes.v = quad_copies[1].tex0.bytes.v;
                row_index += 1;
                packet->tex2.bytes.v = (quad_copies[1].tex0.bytes.v) + 1;
                packet->tex3.bytes.v = (quad_copies[1].tex0.bytes.v) + 1;
                addPrim(scratch->ordering_table, packet);
                quad_copies[1] = *packet;
                next_row_y = ++quad_copies[1].xy0.parts.y;
                quad_copies[1].tex0.bytes.v += 1;
                wave_phase = wave_phase + effect->row_phase_step;
                packet++;
                if (wave_phase >= 0x1001) {
                    wave_phase -= 0x1000;
                }
            }
            while (next_row_y < quad_copies[0].xy2.parts.y);
        }
        else {
            draw_callback = frame->data.callback;
            if (draw_callback != 0) {
                draw_callback_arg = callback_arg;
                packet = draw_callback(effect, draw_callback_arg, sprite, frame, packet);
            }
        }
        if ((s8) frame->flags < 0) break;
        frame++;
    } while (1);
    if (saved_draw_mode != 0) {
        change = (PriorityAndSpriteQuad *)packet;
        SetPriority(&change->priority, 0, 1);
        addPrim(scratch->ordering_table, &change->priority);
        packet = &change->quad;
    }
    PopMatrix();
    final_context = render_state->draw_buffer;
    final_context->packetCursor = packet;
}

/* Queues clipping packets around the effect draw and optionally clears the supplied rectangle. */
void draw_effect_and_restore_clip(OrbChildEffect *draw_data, GpuRectBuffer *clip_rect, SignedPair16 *screen_pos, u16 clear_rect, s16 draw_param)
{
    SignedPair16 draw_pos;
    s32 draw_y;
    s32 rect_y;
    DR_AREA *clip_packet;

    u32 *order_table;
    GpuContext **state_slot = &g_game_work.draw_buffer;
    GpuContext *draw_page;
    GpuContext *packet_page;
    s16 offset_y;

    draw_page = g_game_work.draw_buffer;
    clip_packet = draw_page->packetCursor;
    offset_y = draw_page != upper_draw_context;
    draw_page->packetCursor = clip_packet + 1;
    SetDrawArea(clip_packet, &g_game_work.draw_buffer->draw.clip);
    order_table = &draw_page->orderTag[528];
    addPrim(order_table, clip_packet);

    draw_pos.x = screen_pos->x;
    draw_y = screen_pos->y;
    if (offset_y != 0) {
        draw_y -= 0xE0;
    }
    draw_pos.y = draw_y;
    render_rotated_effect_quads(&draw_pos, draw_data, order_table, draw_param);

    if (clear_rect != 0) {
        SpriteClipFillPacket *fill_packet;

        packet_page = g_game_work.draw_buffer;
        fill_packet = packet_page->packetCursor;
        packet_page->packetCursor = fill_packet + 1;
        fill_packet->command = GPU_COLOR_WORD(GPU_TILE, 0);
        fill_packet->tag.len = GPU_TILE_LENGTH;
        fill_packet->xy.parts.x = clip_rect->rect.x;
        rect_y = clip_rect->rect.y;
        if (offset_y != 0) {
            rect_y -= 0xE0;
        }
        fill_packet->xy.parts.y = rect_y;
        fill_packet->size = clip_rect->words[1];
        addPrim(order_table, fill_packet);
    }

    packet_page = *state_slot;
    clip_packet = packet_page->packetCursor;
    packet_page->packetCursor = clip_packet + 1;
    SetDrawArea(clip_packet, &clip_rect->rect);
    addPrim(order_table, clip_packet);
}
