#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
/* Draws linked mesh quads using the selected orientation mode. */
#include "dungeon/effect/oriented_mesh_quads_g00367.h"
#include "shared/game_work.h"
#include "dungeon/effect.h"
#include "engine/graphics/sprite_scratch.h"

/* Process each linked state with draw_mesh_quads_with_orientation_mode in mode zero. */
s32 draw_linked_segment_aligned_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *data) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, data, data->depth_bias, 0);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        data = next_node->sprite;
    }
    return 0;
}

/* Process each linked state with draw_mesh_quads_with_orientation_mode in mode one. */
s32 draw_linked_oriented_mesh_quads(void *initial_state, struct ObjectPosition *position, SpriteFrameState *data) {
    void *state = initial_state;
    ObjectNodeHeader *next_node;
    s32 mode = 1;

    for (;;) {
        draw_mesh_quads_with_orientation_mode(state, position, data, data->depth_bias, mode);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == 0) {
            break;
        }
        state = NODE_BODY(next_node);
        position = next_node->position;
        data = next_node->sprite;
    }
    return 0;
}

/* Projects sprite parts between two endpoints and queues visible textured quads. */
void draw_mesh_quads_with_orientation_mode(void *unused, void *endpoints_arg, SpriteFrameState *sprite, s16 depth_bias, s16 orient_mode) {
    S_800CEFB8_2 *endpoints = endpoints_arg;
    s32 camera_rot_x;
    s32 camera_rot_z;
    s32 camera_rot_y;
    s32 rotation_z;
    s32 visible_abc;
    s32 visible_ab;
    s16 draw_mode;
    s32 mean_depth;
    s32 sort_depth;
    s32 coord_work;
    s32 coord_end;
    s32 visible_c;
    s32 visible_a;
    s32 visible_b;
    s32 visible_d;
    u16 end_y;
    u16 end_x;
    u16 start_x;
    u16 second_coord;
    s32 start_depth;
    u8 * end_depth;
    s32 otz2;
    s32 origin_x;
    s32 origin_y;
    u16 sprite_flags;
    u16 segment_angle;
    s32 texture_override;
    u16 packet_code;
    u8 right_u;
    u8 bottom_v;
    S_800CEFB8_8 *draw_packet;
    void *global_base;
    S_800CEFB8_6 *part;
    GameWork *render_state;
    S_800CEFB8_8 *packet_next;

    S_SCRATCH *scratch;
    scratch = (S_SCRATCH *)0x1F800000;
    global_base = g_game_work.draw_buffer;


    scratch->translate_z = 0;
    scratch->unk_08C = 0;
    scratch->unk_084 = 0;
    scratch->unk_07C = 0;
    scratch->unk_074 = 0;
    scratch->ordering_table = global_base + 0xB0;
    packet_next = ((S_800CEFB8_0 *)global_base)->unk_8D0;
    sprite->flags = (u16) (sprite->flags | 0x8000);
    scratch->endpoint_x = (u16) endpoints->unk_02;
    scratch->endpoint_y = (u16) endpoints->unk_06;
    render_state = &g_game_work;
    scratch->endpoint_z = (u16) endpoints->unk_0A;
    start_depth = RotTransPers((void *)0x1F800000, (void *)0x1F8000B8, (void *)0x1F800090, (void *)0x1F800094);
    scratch->sort_depth = start_depth;
    second_coord = endpoints->unk_0E;
    scratch->endpoint_x = second_coord;
    second_coord = endpoints->unk_12;
    scratch->endpoint_y = second_coord;
    second_coord = endpoints->unk_16;
    scratch->endpoint_z = second_coord;
    otz2 = RotTransPers(scratch, (void *)0x1F8000F0, (void *)0x1F800090, (void *)0x1F800094);
    end_y = scratch->end_screen_y;
    packet_code = scratch->start_screen_y;
    end_x = scratch->end_screen_x;
    start_x = scratch->start_screen_x;
    scratch->sort_depth = (s32)(scratch->sort_depth + otz2) >> 1;
    scratch->segment_angle = ratan2((s16)end_y - (s16)packet_code,
                                (s16)end_x - (s16)start_x,
                                (s16)end_x);
    end_depth = (u8 *)&sprite_projection_matrix;
    mean_depth = scratch->sort_depth;
    ((S_800CEFB8_3 *)(s32 *)end_depth)->unk_1C = (s32) (mean_depth * 4);
    sort_depth = mean_depth - depth_bias;
    scratch->sort_depth = sort_depth;
    draw_mode = orient_mode;
    if ((u32) sort_depth < 0x1E0U) {
        PushMatrix();
        scratch->start_screen_x -= 0xA0;
        coord_end = scratch->start_screen_y;
        scratch->start_screen_y = coord_end - 0x78;
        scratch->end_screen_x -= 0xA0;
        scratch->end_screen_y -= 0x78;
        camera_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        camera_rot_z = render_state->view.camera_rotation.parts.camera_rotation_y;
        camera_rot_y = render_state->view.camera_rotation.parts.viewAngle;
        scratch->scale_x = camera_rot_x;
        scratch->scale_y = camera_rot_z;
        scratch->scale_z = camera_rot_y;
        scratch->rotation_x = (u16) sprite->angle_x;
        rotation_z = (sprite->angle_z - camera_rot_z) + render_state->view.view_rotation_offset.parts.view_rotation_offset_z;
        if (orient_mode == 0) {
            segment_angle = scratch->segment_angle;
            rotation_z += (s16)segment_angle;
        }
        {
            s32 rotation_y;
            scratch->rotation_z = rotation_z;
            rotation_y = sprite->angle_y;
            scratch->rotation_y = (s16) ((((u16) scratch->scale_z + 0x100) & 0x1FF) + (s16) (rotation_y - 0x100));
            origin_x = sprite->offset_x;
            scratch->translate_x = (s32) origin_x;
            scratch->sprite_offset_x = origin_x;
            origin_y = sprite->offset_y;
            scratch->translate_y = (s32) origin_y;
            scratch->sprite_offset_y = origin_y;
            RotMatrix(&SPRITE_SCRATCH->angles, &SPRITE_SCRATCH->matrix_D0);
        }
        {
            s32 scale_x;
            s32 scale_y;
            s32 scale_z;
            scale_x = sprite->scale_x;
            scratch->scale_x = scale_x;
            scale_y = sprite->scale_y;
            scale_z = 0x1000;
            scratch->scale_z = scale_z;
            scratch->scale_y = scale_y;
            ScaleMatrix(&SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->input);
        }
        CompMatrix(end_depth, &SPRITE_SCRATCH->matrix_D0, &SPRITE_SCRATCH->matrix_50);
        SetTransMatrix(&SPRITE_SCRATCH->matrix_50);
        SetRotMatrix(&SPRITE_SCRATCH->matrix_50);
        part = sprite->source;
        scratch->sprite_flags = (u16) sprite->flags;
        for (;;) {
        if (!(part->unk_00 & 0x20)) {
            scratch->texture_u.s32 = (s32) part->unk_08;
            scratch->texture_v = (s32) part->unk_09;
            scratch->texture_width.s32 = (s32) part->unk_0A;
            scratch->texture_height.s32 = (s32) part->unk_0B;
            {
                s16 edge_coord;
                s8 part_coord;
                u16 axis_adjust;
                s32 axis_extent;
                if ((part->unk_00 ^ scratch->sprite_flags) & 1) {
                    part_coord = part->unk_02;
                    axis_adjust = scratch->sprite_offset_x;
                    axis_extent = (u16) scratch->texture_width.s32;
                    edge_coord = -part_coord - axis_adjust;
                    scratch->unk_080 = edge_coord;
                    scratch->unk_070 = edge_coord;
                    edge_coord -= axis_extent;
                    scratch->unk_088 = edge_coord;
                    scratch->unk_078 = edge_coord;
                } else {
                    part_coord = part->unk_02;
                    axis_adjust = scratch->sprite_offset_x;
                    axis_extent = (u16) scratch->texture_width.s32;
                    edge_coord = part_coord - axis_adjust;
                    scratch->unk_080 = edge_coord;
                    scratch->unk_070 = edge_coord;
                    edge_coord += axis_extent;
                    scratch->unk_088 = edge_coord;
                    scratch->unk_078 = edge_coord;
                }
            }
            {
                s16 edge_coord;
                s8 part_coord;
                u16 axis_adjust;
                s32 axis_extent;
                if ((part->unk_00 ^ scratch->sprite_flags) & 2) {
                    part_coord = part->unk_03;
                    axis_adjust = scratch->sprite_offset_y;
                    axis_extent = (u16) scratch->texture_height.s32;
                    edge_coord = -part_coord - axis_adjust;
                    scratch->unk_07A = edge_coord;
                    scratch->unk_072 = edge_coord;
                    edge_coord -= axis_extent;
                    scratch->unk_08A = edge_coord;
                    scratch->unk_082 = edge_coord;
                } else {
                    part_coord = part->unk_03;
                    axis_adjust = scratch->sprite_offset_y;
                    axis_extent = (u16) scratch->texture_height.s32;
                    edge_coord = part_coord - axis_adjust;
                    scratch->unk_07A = edge_coord;
                    scratch->unk_072 = edge_coord;
                    edge_coord += axis_extent;
                    scratch->unk_08A = edge_coord;
                    scratch->unk_082 = edge_coord;
                }
            }
            RotTransPers4(&scratch->unk_070, &scratch->unk_078, &scratch->unk_080, &scratch->unk_088,
                          &packet_next->unk_08, &packet_next->unk_10, &packet_next->unk_18,
                          &packet_next->unk_20, &scratch->depth_cue, &scratch->gte_flag);
            if (draw_mode != 0) {
                if ((scratch->start_screen_y << 0x10) < (scratch->end_screen_y << 0x10)) {
                    packet_next->unk_08 = packet_next->unk_08 + scratch->start_screen_x;
                    packet_next->unk_10 = (u16) (packet_next->unk_10 + scratch->start_screen_x);
                    packet_next->unk_0A = (u16) (packet_next->unk_0A + scratch->start_screen_y);
                    packet_next->unk_12 = (u16) (packet_next->unk_12 + scratch->start_screen_y);
                    packet_next->unk_18 = (u16) (packet_next->unk_18 + scratch->end_screen_x);
                    packet_next->unk_20 = packet_next->unk_20 + scratch->end_screen_x;
                    packet_next->unk_1A = (u16) (packet_next->unk_1A + scratch->end_screen_y);
                    packet_next->unk_22 = (u16) (packet_next->unk_22 + scratch->end_screen_y);
                } else {
                    packet_next->unk_18 = (u16) (packet_next->unk_18 + scratch->start_screen_x);
                    packet_next->unk_20 = packet_next->unk_20 + scratch->start_screen_x;
                    packet_next->unk_1A = (u16) (packet_next->unk_1A + scratch->start_screen_y);
                    packet_next->unk_22 = (u16) (packet_next->unk_22 + scratch->start_screen_y);
                    packet_next->unk_08 = packet_next->unk_08 + scratch->end_screen_x;
                    packet_next->unk_10 = (u16) (packet_next->unk_10 + scratch->end_screen_x);
                    packet_next->unk_0A = (u16) (packet_next->unk_0A + scratch->end_screen_y);
                    packet_next->unk_12 = (u16) (packet_next->unk_12 + scratch->end_screen_y);
                }
            } else {
                packet_next->unk_18 = (u16) (packet_next->unk_18 + scratch->start_screen_x);
                packet_next->unk_1A = (u16) (packet_next->unk_1A + scratch->start_screen_y);
                packet_next->unk_10 = (u16) (packet_next->unk_10 + scratch->end_screen_x);
                packet_next->unk_12 = (u16) (packet_next->unk_12 + scratch->end_screen_y);
                packet_next->unk_08 = packet_next->unk_08 + scratch->start_screen_x;
                packet_next->unk_0A = (u16) (packet_next->unk_0A + scratch->start_screen_y);
                packet_next->unk_20 = packet_next->unk_20 + scratch->end_screen_x;
                packet_next->unk_22 = (u16) (packet_next->unk_22 + scratch->end_screen_y);
            }
            visible_a = 0;
            if ((u32) (((u16)packet_next->unk_08 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = (packet_next->unk_0A + 0x20) & 0xFFFF;
                visible_a = (u32) coord_work < 0x121U;
            }
            visible_b = 0;
            if ((u32) ((packet_next->unk_10 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = (packet_next->unk_12 + 0x20) & 0xFFFF;
                visible_b = (u32) coord_work < 0x121U;
            }
            visible_c = 0;
            visible_ab = visible_a | visible_b;
            if ((u32) ((packet_next->unk_18 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = (packet_next->unk_1A + 0x20) & 0xFFFF;
                visible_c = (u32) coord_work < 0x121U;
            }
            visible_d = 0;
            visible_abc = visible_ab | visible_c;
            if ((u32) (((u16)packet_next->unk_20 + 0x20) & 0xFFFF) < 0x181U) {
                coord_work = (packet_next->unk_22 + 0x20) & 0xFFFF;
                visible_d = (u32) coord_work < 0x121U;
            }
            coord_work = visible_abc | visible_d;
            if (coord_work != 0) {
                packet_next->unk_03 = 9;
                sprite->flags = (u16) (sprite->flags & 0x7FFF);
                coord_work = scratch->texture_width.s32;
                coord_end = scratch->texture_u.s32;
                coord_work -= 1;
                {
                    s32 total_coord = coord_work + coord_end;
                    coord_end = total_coord;
                }
                scratch->texture_width.s32 = coord_end;
                if (coord_end & 0x100) {
                    coord_work = coord_end - 1;
                    scratch->texture_width.s32 = coord_work;
                }
                coord_work = scratch->texture_height.s32;
                coord_end = scratch->texture_v;
                coord_work -= 1;
                {
                    s32 total_coord = coord_work + coord_end;
                    coord_end = total_coord;
                }
                scratch->texture_height.s32 = coord_end;
                if (coord_end & 0x100) {
                    coord_work = coord_end - 1;
                    scratch->texture_height.s32 = coord_work;
                }
                scratch->texture_height.s32 <<= 8;
                scratch->texture_v <<= 8;
                texture_override = sprite->clut;
                if (texture_override != 0) {
                    if (scratch->sprite_flags & 0x100) {
                        packet_next->unk_0E = texture_override;
                    } else {
                        coord_work = part->unk_06;
                        {
                            s32 texture_sum = texture_override + coord_work;
                            coord_work = texture_sum;
                        }
                        packet_next->unk_0E = coord_work;
                    }
                } else {
                    coord_work = (u16) part->unk_06;
                    packet_next->unk_0E = coord_work;
                }
                packet_next->unk_0C = (s16) ((u16) scratch->texture_v + (u16) scratch->texture_u.s32);
                packet_next->unk_14.s16 = (s16) ((u16) scratch->texture_v + (u16) scratch->texture_width.s32);
                texture_override = sprite->tpage_abr;
                if (texture_override != 0) {
                    coord_work = part->unk_04;
                    coord_work &= 0xFF9F;
                    {
                        s32 texture_sum = texture_override + coord_work;
                        coord_work = texture_sum;
                    }
                } else {
                    coord_work = (u16) part->unk_04;
                }
                packet_next->unk_16 = coord_work;
                {
                    s32 left_x;
                    s32 packed_uv;
                    s32 right_uv;
                    packet_next->unk_1C.at00.v = (s16) (scratch->texture_height.u16 | scratch->texture_u.u16);
                    left_x = packet_next->unk_08;
                    packed_uv = scratch->texture_height.u16;
                    right_uv = scratch->texture_width.u16;
                    packed_uv |= right_uv;
                    packet_next->unk_24.at00.v = (s16) packed_uv;
                    if (packet_next->unk_20 < left_x) {
                        right_u = packet_next->unk_24.at00u.v;
                        packet_next->unk_24.at00u.v = (u8) (right_u + 0xFF);
                        packet_next->unk_14.u8 = right_u;
                    }
                }
                if ((s16) packet_next->unk_0A > (s16) packet_next->unk_22) {
                    bottom_v = packet_next->unk_24.at01.v;
                    packet_next->unk_24.at01.v = (u8) (bottom_v + 0xFF);
                    packet_next->unk_1C.at01.v = bottom_v;
                }
                packet_code = part->unk_01;
                sprite->color.c.code = packet_code;
                sprite_flags = scratch->sprite_flags;
                if (sprite_flags & 8) {
                    if (sprite_flags & 4) {
                        coord_work = packet_code | 2;
                    } else {
                        coord_work = packet_code & 0xFD;
                    }
                    sprite->color.c.code = coord_work;
                }
                draw_packet = packet_next;
                packet_next->unk_04 = (s32) sprite->color.word;
                packet_next = packet_next + 1;
                AddPrim(scratch->ordering_table + (scratch->sort_depth * 4), draw_packet);
            }
        }
        if ((s8) part->unk_00 < 0) {
            break;
        }
        part = part + 1;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet_next;
}
