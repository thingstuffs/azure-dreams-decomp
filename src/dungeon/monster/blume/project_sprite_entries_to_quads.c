#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/blume/project_sprite_entries_to_quads.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/monster/blume.h"
#include "dungeon/monster/blume/fading_motion.h"
#include "dungeon/effect/shaded_quad_scratch.h"


/*
 * Projects flipped sprite quads with depth and screen checks, dispatches custom drawing entries,
 * and queues packets. The spell attaches the sprite commands to this same
 * fading body. The motion callback shrinks its width and increases its height.
 */
void project_sprite_entries_to_quads(BlumeFadingMotionBody *effect, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    s32 screen_y3;
    register s32 view_rot_z;
    register s32 view_rot_x;
    register s32 view_rot_y;
    s16 top_y;
    s16 bottom_y;
    s16 flipped_left_x;
    s16 left_x;
    s16 right_x;
    s16 flipped_top_y;
    s32 first_three_visible;
    s32 first_two_visible;
    u32 *ot_entry;
    u32 packet_addr;
    s32 corner2_visible;
    s32 corner0_visible;
    s32 corner1_visible;
    s32 corner3_visible;
    u32 view_y_angle;
    u16 field_value;
    u32 tex_word;
    u32 scale_y;
    u32 depth;
    u32 ot_index;
    u32 neg_width;
    u32 depth_scaled;
    register u32 coord_offset;
    u32 uv_right;
    GpuContext *state;
    s16 screen_offset;
    s16 screen_offset_2;
    register u32 coord_value;
    s32 packet_code;
    u8 right_u;
    u8 bottom_v;
    s32 blend_code;
    void *(*draw_callback)(void *, void *, void *, void *, void *);
    T_80170874_S_80DB9000_7 *render_data;
    GameWork *render_state;
    T_80170874_S_80DB9000_9 *packet;
    register ShadedQuadScratch *scratch_page;
    scratch_page = SHADED_QUAD_SCRATCH;

    state = g_game_work.draw_buffer;
    scratch_page->local_matrix.t[2] = 0;
    scratch_page->vertices[3].vz = 0;
    scratch_page->vertices[2].vz = 0;
    scratch_page->vertices[1].vz = 0;
    scratch_page->vertices[0].vz = 0;
    scratch_page->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch_page->position.vx = position->x.w.i;
    scratch_page->position.vy = position->y.w.i;
    scratch_page->position.vz = position->z.w.i;
    packet = state->packetCursor;
    render_state = &g_game_work;
    scratch_page->ot_index = RotTransPers(&scratch_page->position, (s32 *)&scratch_page->screen_origin, &scratch_page->depth_cue, &scratch_page->gte_flag);
    sprite->flags = (u16)(sprite->flags | 0x8000);
    depth = scratch_page->ot_index;
    depth_scaled = depth * 4;
    depth -= 0xA;
    ot_index = depth - depth_bias;
    render_data = (T_80170874_S_80DB9000_7 *)&sprite_projection_matrix;
    render_data->unk_1C = (s32)depth_scaled;
    scratch_page->ot_index = ot_index;
    if (ot_index < 0x1D6U) {
        PushMatrix();
        screen_offset_2 = scratch_page->screen_origin.x;
        screen_offset_2 -= 0xA0;
        scratch_page->screen_origin.x = screen_offset_2;
        screen_offset = scratch_page->screen_origin.y;
        view_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        view_rot_y = render_state->view.camera_rotation.parts.camera_rotation_y;
        view_rot_z = render_state->view.camera_rotation.parts.viewAngle;
        screen_offset -= 0x78;
        scratch_page->screen_origin.y = screen_offset;
        scratch_page->scale.vx = view_rot_x;
        scratch_page->scale.vy = view_rot_y;
        scratch_page->scale.vz = view_rot_z;
        field_value = sprite->angle_x;
        view_y_angle = (u16)scratch_page->scale.vy;
        scratch_page->angles.vx = field_value;
        coord_offset = sprite->angle_z;
        coord_value = ((u16)render_state->view.view_rotation_offset.view_rotation_offset_z);
        coord_offset -= view_y_angle;
        coord_value += coord_offset;
        scratch_page->angles.vz = coord_value;
        coord_offset = sprite->angle_y;
        coord_value = (u16)scratch_page->scale.vz;
        coord_offset -= 0x100;
        coord_value = (coord_value + 0x100) & 0x1FF;
        coord_offset += coord_value;
        scratch_page->angles.vy = coord_offset;
        tex_word = sprite->offset_x;
        scratch_page->local_matrix.t[0] = tex_word;
        scratch_page->sprite_offset_x = tex_word;
        coord_value = sprite->offset_y;
        scratch_page->local_matrix.t[1] = coord_value;
        scratch_page->sprite_offset_y = coord_value;
        RotMatrix(&scratch_page->angles, &scratch_page->local_matrix, view_y_angle, view_rot_z);
        scratch_page->scale.vx = sprite->scale_x;
        scale_y = sprite->scale_y;
        scratch_page->scale.vz = 0x1000;
        scratch_page->scale.vy = scale_y;
        ScaleMatrix(&scratch_page->local_matrix, &scratch_page->scale);
        CompMatrix(render_data, &scratch_page->local_matrix, &scratch_page->composed_matrix);
        SetTransMatrix(&scratch_page->composed_matrix);
        SetRotMatrix(&scratch_page->composed_matrix);
        render_data = sprite->source;
        scratch_page->render_flags = sprite->flags;
        for (;;) {
        if (!(render_data->unk_00 & 0x20)) {
            scratch_page->uv_u_start = render_data->unk_08.u8.unk_00;
            scratch_page->uv_v_start = render_data->unk_08.u8.unk_01;
            scratch_page->uv_u_extent = render_data->unk_08.u8.unk_02;
            scratch_page->uv_v_extent = render_data->unk_08.u8.unk_03;
            if ((render_data->unk_00 ^ scratch_page->render_flags) & 1) {
                flipped_left_x = (0 - ((s32)(0 - effect->width) / 2)) - scratch_page->sprite_offset_x;
                scratch_page->vertices[2].vx = flipped_left_x;
                scratch_page->vertices[0].vx = flipped_left_x;
                right_x = flipped_left_x - effect->width;
            } else {
                neg_width = 0 - effect->width;
                left_x = ((s32)(neg_width + (neg_width >> 0x1F)) >> 1) - scratch_page->sprite_offset_x;
                scratch_page->vertices[2].vx = left_x;
                scratch_page->vertices[0].vx = left_x;
                coord_offset = (u16)effect->width;
                right_x = left_x + coord_offset;
            }
            scratch_page->vertices[3].vx = right_x;
            scratch_page->vertices[1].vx = right_x;
            if ((render_data->unk_00 ^ scratch_page->render_flags) & 2) {
                flipped_top_y = effect->height - scratch_page->sprite_offset_y;
                scratch_page->vertices[1].vy = flipped_top_y;
                scratch_page->vertices[0].vy = flipped_top_y;
                bottom_y = flipped_top_y - effect->height;
                scratch_page->vertices[3].vy = bottom_y;
                scratch_page->vertices[2].vy = bottom_y;
            } else {
                top_y = (0 - effect->height) - scratch_page->sprite_offset_y;
                scratch_page->vertices[1].vy = top_y;
                scratch_page->vertices[0].vy = top_y;
                coord_offset = effect->height;
                bottom_y = top_y + coord_offset;
                scratch_page->vertices[3].vy = bottom_y;
                scratch_page->vertices[2].vy = bottom_y;
            }
            /* BYTES: The projector writes each screen point as a packed word. */
            RotTransPers4(&scratch_page->vertices[0], &scratch_page->vertices[1],
                &scratch_page->vertices[2], &scratch_page->vertices[3],
                (s32 *)&scratch_page->projected_vertices[0],
                (s32 *)&scratch_page->projected_vertices[1],
                (s32 *)&scratch_page->projected_vertices[2],
                (s32 *)&scratch_page->projected_vertices[3],
                &scratch_page->depth_cue, &scratch_page->gte_flag);
            packet->unk_08 = scratch_page->projected_vertices[0].x + scratch_page->screen_origin.x;
            packet->unk_0A = scratch_page->projected_vertices[0].y + scratch_page->screen_origin.y;
            packet->unk_10 = scratch_page->projected_vertices[1].x + scratch_page->screen_origin.x;
            packet->unk_12 = scratch_page->projected_vertices[1].y + scratch_page->screen_origin.y;
            packet->unk_18 = scratch_page->projected_vertices[2].x + scratch_page->screen_origin.x;
            packet->unk_1A = scratch_page->projected_vertices[2].y + scratch_page->screen_origin.y;
            corner0_visible = 0;
            packet->unk_20 = scratch_page->projected_vertices[3].x + scratch_page->screen_origin.x;
            screen_y3 = scratch_page->projected_vertices[3].y + scratch_page->screen_origin.y;
            packet->unk_22 = screen_y3;
            if ((u32)((packet->unk_08 + 0x20) & 0xFFFF) < 0x181U) {
                u32 y_bound = (u32)((packet->unk_0A + 0x20) & 0xFFFF);
                corner0_visible = y_bound < 0x121U;
            }
            corner1_visible = 0;
            if ((u32)((packet->unk_10 + 0x20) & 0xFFFF) < 0x181U) {
                u32 y_bound = (u32)((packet->unk_12 + 0x20) & 0xFFFF);
                corner1_visible = y_bound < 0x121U;
            }
            corner2_visible = 0;
            first_two_visible = corner0_visible | corner1_visible;
            if ((u32)((packet->unk_18 + 0x20) & 0xFFFF) < 0x181U) {
                u32 y_bound = (u32)((packet->unk_1A + 0x20) & 0xFFFF);
                corner2_visible = y_bound < 0x121U;
            }
            corner3_visible = 0;
            first_three_visible = first_two_visible | corner2_visible;
            if ((u32)((packet->unk_20 + 0x20) & 0xFFFF) < 0x181U) {
                u32 y_bound = (u32)((screen_y3 + 0x20) & 0xFFFF);
                corner3_visible = y_bound < 0x121U;
            }
            if ((first_three_visible | corner3_visible) != 0) {
                packet->unk_03 = 9;
                sprite->flags = (u16)(sprite->flags & 0x7FFF);
                {
                    u32 texel_count = scratch_page->uv_u_extent;
                    u32 texel_base = scratch_page->uv_u_start;
                    texel_count -= 1;
                    uv_right = texel_count + texel_base;
                }
                scratch_page->uv_u_extent = uv_right;
                if (uv_right & 0x100) {
                    blend_code = uv_right - 1;
                    scratch_page->uv_u_extent = blend_code;
                }
                {
                    u32 texel_count = scratch_page->uv_v_extent;
                    u32 texel_base = scratch_page->uv_v_start;
                    texel_count -= 1;
                    uv_right = texel_count + texel_base;
                }
                scratch_page->uv_v_extent = uv_right;
                if (uv_right & 0x100) {
                    blend_code = uv_right - 1;
                    scratch_page->uv_v_extent = blend_code;
                }
                scratch_page->uv_v_extent <<= 8;
                scratch_page->uv_v_start <<= 8;
                if (scratch_page->render_flags & 0x100) {
                    packet->unk_0E = sprite->clut;
                } else {
                    packet->unk_0E = (s16)(sprite->clut + render_data->unk_06);
                }
                packet->unk_0C = (s16)((u16)scratch_page->uv_v_start + (u16)scratch_page->uv_u_start);
                packet->unk_14.s16 = (s16)((u16)scratch_page->uv_v_start + (u16)scratch_page->uv_u_extent);
                if (sprite->tpage_abr != 0) {
                    field_value = (render_data->unk_04 & 0xFF9F) + sprite->tpage_abr;
                } else {
                    field_value = render_data->unk_04;
                }
                packet->unk_16 = field_value;
                packet->unk_1C.s16 = (s16)((u16)scratch_page->uv_v_extent | (u16)scratch_page->uv_u_start);
                packet->unk_24.s16 = (u16)scratch_page->uv_v_extent | (u16)scratch_page->uv_u_extent;
                if ((s16)packet->unk_08 > (s16)packet->unk_20) {
                    right_u = packet->unk_24.u8.unk_24;
                    packet->unk_24.u8.unk_24 = (u8)(right_u + 0xFF);
                    packet->unk_14.u8 = right_u;
                }
                if ((s16)packet->unk_0A > packet->unk_22) {
                    bottom_v = packet->unk_24.u8.unk_25;
                    packet->unk_24.u8.unk_25 = (u8)(bottom_v + 0xFF);
                    packet->unk_1C.u8.unk_1D = bottom_v;
                }
                packet_code = render_data->unk_01;
                sprite->color.c.code = packet_code;
                uv_right = scratch_page->render_flags;
                if (uv_right & 8) {
                    blend_code = uv_right & 4;
                    if (blend_code) {
                        blend_code = packet_code | 2;
                    } else {
                        blend_code = packet_code & 0xFD;
                    }
                    sprite->color.c.code = blend_code;
                }
                packet_addr = (unsigned long)packet & 0xFFFFFF;
                packet->unk_04 = (s32)sprite->color.word;
                /* BYTES: Preserve the depth scale before each bucket address. */
                {
                    u32 *ot = (u32 *)((scratch_page->ot_index * sizeof(*scratch_page->ordering_table)) +
                                      (unsigned long)scratch_page->ordering_table);
                    setaddr(packet, getaddr(ot));
                }
                ot_entry = (u32 *)((scratch_page->ot_index * sizeof(*scratch_page->ordering_table)) +
                                      (unsigned long)scratch_page->ordering_table);
                packet = (T_80170874_S_80DB9000_9 *)((u8 *)packet + 0x28);
                *ot_entry = (*ot_entry & 0xFF000000) | packet_addr;
            }
        } else {
            draw_callback = (void *(*)(void *, void *, void *, void *, void *))render_data->unk_08.void_ptr;
            if (draw_callback != NULL) {
                packet = draw_callback(effect, position, sprite, render_data, packet);
            }
        }
        if ((s8)render_data->unk_00 < 0) {
            break;
        }
        render_data = (T_80170874_S_80DB9000_7 *)((u8 *)render_data + 0xC);
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet;
}
