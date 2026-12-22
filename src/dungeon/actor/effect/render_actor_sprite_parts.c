#include "shared/sprite_part_command.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"

#include "common.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor/effect.h"



typedef struct S_func_800CDFD8_1 {
    u16 unk_00;
    u16 unk_02;
    u16 unk_04;
    u8 pad_06[0x2];
    u32 unk_08;
    u32 unk_0C;
    u32 unk_10;
    u32 texture_height;
    u8 pad_18[0x8];
    u32 unk_20;
    /* UNION: render_actor_sprite_parts saves the sprite flags at scratchpad +0x24 as a halfword and tests
     * bits 2 and 3 of that same location as a word. */
    union {
        u32 unk_24_u32;
        u16 unk_24_u16;
    } unk_24;
    u8 pad_28[0x8];
    VECTOR input;
    u8 pad_40[0x10];
    MATRIX composed_matrix;
    u16 unk_70;
    u16 unk_72;
    u16 unk_74;
    u8 pad_76[0x2];
    u16 unk_78;
    u16 unk_7A;
    u16 unk_7C;
    u8 pad_7E[0x2];
    u16 unk_80;
    u16 unk_82;
    u16 unk_84;
    u8 pad_86[0x2];
    u16 unk_88;
    u16 unk_8A;
    u16 unk_8C;
    u8 pad_8E[0x2A];
    u16 unk_B8;
    u16 unk_BA;
    u8 pad_BC[0x4];
    u32 unk_C0;
    u8 pad_C4[0xC];
    MATRIX local_matrix;
    u16 unk_F0;
    u16 unk_F2;
    u16 unk_F4;
    u16 unk_F6;
    u16 unk_F8;
    u16 unk_FA;
    u16 unk_FC;
    u16 unk_FE;
    SVECTOR angles;
    u16 unk_108;
    u16 unk_10A;
} S_func_800CDFD8_1;





/* Project sprite parts into textured quads and link visible quads into the ordering table. */
void render_actor_sprite_parts(void *unused, MovingPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    s32 screen_y3;
    s16 flipped_left_x;
    s16 flipped_bottom_x;
    s16 left_x;
    s32 first_three_visible;
    s16 edge_y;
    s16 bottom_left_x;
    s32 matrix_xx;
    s32 matrix_yy;
    s32 *ot_entry;
    s32 *ot_link;
    u32 address_mask;
    u32 packet_address;
    u32 packet_tag;
    u32 packet_header;
    u32 ot_tag;
    s32 color2;
    s32 color3;
    s32 first_two_visible;
    s32 vertex2_visible;
    s32 vertex0_visible;
    s32 vertex1_visible;
    s32 vertex3_visible;
    u32 width;
    u32 flipped_width;
    u32 screen_bound;
    u32 any_visible;
    u32 depth;
    u32 ot_depth;
    u8 part_u;
    u8 part_v;
    u8 part_width;
    u8 part_height;
    u8 scaled_right_u;
    u8 scaled_bottom_v;
    u8 flipped_right_u;
    u8 flipped_bottom_v;
    S_func_800CDFD8_1 *scratch;
    MATRIX *projection_matrix;
    SpritePartCommand *part;
    GameWork *render_state;
    POLY_GT4 *packet;
    GpuContext *render_root;
    s32 camera_rot_x;
    s32 camera_rot_y;
    s32 camera_rot_z;
    s32 rotation_delta;
    s32 rotation_z;
    s32 rotation_y;
    s32 camera_y;
    void *angles;
    u32 scale_y;

    scratch = (S_func_800CDFD8_1 *)0x1F800000;
    render_state = &g_game_work;
    render_root = g_game_work.draw_buffer;
    scratch->local_matrix.t[2] = 0;
    scratch->unk_8C = 0;
    scratch->unk_84 = 0;
    scratch->unk_7C = 0;
    scratch->unk_74 = 0;
    scratch->unk_20 = (u8 *)render_root + 0xB0;
    scratch->unk_00 = position->x;
    scratch->unk_02 = position->y;
    scratch->unk_04 = position->z;
    packet = (POLY_GT4 *)render_root->packetCursor;
    scratch->unk_C0 = RotTransPers((void *)0x1F800000, (void *)0x1F8000B8, (void *)0x1F800090, (void *)0x1F800094);
    sprite->flags |= 0x8000;
    depth = scratch->unk_C0;
    projection_matrix = &sprite_projection_matrix;
    projection_matrix->t[2] = (s32) (depth * 4);
    ot_depth = depth - (depth_bias + 0xA);
    scratch->unk_C0 = ot_depth;
    if (ot_depth < 0x1D6U) {
        PushMatrix();
        angles = &scratch->angles;
        scratch->unk_B8 -= 0xA0;
        scratch->unk_BA -= 0x78;
        camera_rot_x = render_state->view.camera_rotation.parts.camera_rotation_x;
        camera_rot_y = render_state->view.camera_rotation.parts.camera_rotation_y;
        camera_rot_z = render_state->view.camera_rotation.parts.viewAngle;
        scratch->input.vx = camera_rot_x;
        scratch->input.vy = camera_rot_y;
        scratch->input.vz = camera_rot_z;
        /* BYTES: The conversion reads the unsigned low halfword of the camera Y component before the same slot is reused for scale. */
        camera_y = (u16)scratch->input.vy;
        scratch->angles.vx = sprite->angle_x;
        rotation_delta = sprite->angle_z;
        rotation_z = ((u16)render_state->view.view_rotation_offset.view_rotation_offset_z);
        rotation_delta -= camera_y;
        rotation_z += rotation_delta;
        scratch->angles.vz = rotation_z;
        rotation_y = sprite->angle_y - 0x100;
        rotation_y += ((u16) scratch->input.vz + 0x100) & 0x1FF;
        scratch->angles.vy = rotation_y;
        scratch->unk_108 = scratch->local_matrix.t[0] = sprite->offset_x;
        scratch->unk_10A = scratch->local_matrix.t[1] = sprite->offset_y;
        RotMatrix(angles, &scratch->local_matrix);
        scratch->input.vx = sprite->scale_x;
        scale_y = sprite->scale_y;
        scratch->input.vz = 0x1000;
        scratch->input.vy = scale_y;
        ScaleMatrix(&scratch->local_matrix, &scratch->input);
        CompMatrix(projection_matrix, &scratch->local_matrix, &scratch->composed_matrix);
        SetTransMatrix(&scratch->composed_matrix);
        SetRotMatrix(&scratch->composed_matrix);
        part = sprite->source;
        scratch->unk_24.unk_24_u16 = (u16) sprite->flags;
        for (;;) {
            if (!(part->flags & 0x20)) {
                void *projection_data;
                s32 *projection;

                part_u = part->data.texture.u0;
                scratch->unk_08 = (u32) part_u;
                part_width = part->data.texture.width;
                scratch->unk_10 = (u32) part_width;
                if (((part_u + part_width) >= 0x100) || (sprite->angle_z != 0)) {
                    scratch->unk_10 = part_width - 1;
                }
                part_v = part->data.texture.v0;
                scratch->unk_0C = (u32) part_v;
                part_height = part->data.texture.height;
                scratch->texture_height = (u32) part_height;
                if (((part_v + part_height) >= 0x100) || (sprite->angle_z != 0)) {
                    scratch->texture_height = part_height - 1;
                }
                if ((part->flags ^ scratch->unk_24.unk_24_u16) & 1) {
                    flipped_left_x = (0 - (s8) part->offset_x) - scratch->unk_108;
                    flipped_width = scratch->unk_10;
                    flipped_left_x += (s16) flipped_left_x / 2;
                    scratch->unk_70 = flipped_left_x;
                    flipped_left_x -= (u16) scratch->unk_10 + (s32) flipped_width / 2;
                    scratch->unk_78 = flipped_left_x;
                    flipped_bottom_x = (0 - (s8) part->offset_x) - scratch->unk_108;
                    scratch->unk_80 = flipped_bottom_x;
                    scratch->unk_88 = (s16) (flipped_bottom_x - (u16) scratch->unk_10);
                } else {
                    left_x = (s8) part->offset_x
                        - scratch->unk_108;
                    width = scratch->unk_10;
                    left_x += (s16) left_x / 2;
                    scratch->unk_70 = left_x;
                    left_x += (u16) scratch->unk_10 + (s32) width / 2;
                    scratch->unk_78 = left_x;
                    bottom_left_x = (s8) part->offset_x - scratch->unk_108;
                    scratch->unk_80 = bottom_left_x;
                    scratch->unk_88 = (s16) (bottom_left_x + (u16) scratch->unk_10);
                }
                if ((part->flags ^ scratch->unk_24.unk_24_u16) & 2) {
                    edge_y = (0 - (s8) part->offset_y)
                        - scratch->unk_10A;
                    scratch->unk_7A = edge_y;
                    scratch->unk_72 = edge_y;
                    edge_y -= scratch->texture_height;
                    scratch->unk_8A = edge_y;
                    scratch->unk_82 = edge_y;
                } else {
                    edge_y = (s8) part->offset_y
                        - scratch->unk_10A;
                    scratch->unk_7A = edge_y;
                    scratch->unk_72 = edge_y;
                    edge_y = scratch->texture_height + edge_y;
                    scratch->unk_8A = edge_y;
                    scratch->unk_82 = edge_y;
                }
                projection_data = scratch;
                projection = projection_data;

                RotTransPers4((u8 *)scratch + 0x70, (u8 *)scratch + 0x78, (u8 *)scratch + 0x80, (u8 *)scratch + 0x88,
                    projection + 0xF0 / 4, projection + 0xF4 / 4, projection + 0xF8 / 4, projection + 0xFC / 4,
                    projection + 0x90 / 4, projection + 0x94 / 4);
                packet->x0 = (u16) (scratch->unk_F0 + scratch->unk_B8);
                packet->y0 = (u16) (scratch->unk_F2 + scratch->unk_BA);
                packet->x1 = (u16) (scratch->unk_F4 + scratch->unk_B8);
                packet->y1 = (u16) (scratch->unk_F6 + scratch->unk_BA);
                packet->x2 = (u16) (scratch->unk_F8 + scratch->unk_B8);
                packet->y2 = (u16) (scratch->unk_FA + scratch->unk_BA);
                vertex0_visible = 0;
                packet->x3 = (u16) (scratch->unk_FC + scratch->unk_B8);
                screen_y3 = scratch->unk_FE + scratch->unk_BA;
                packet->y3 = screen_y3;
                if ((u32) ((packet->x0 + 0x20) & 0xFFFF) < 0x181U) {
                    screen_bound = (packet->y0 + 0x20) & 0xFFFF;
                    vertex0_visible = screen_bound < 0x121U;
                }
                vertex1_visible = 0;
                if ((u32) ((packet->x1 + 0x20) & 0xFFFF) < 0x181U) {
                    screen_bound = (packet->y1 + 0x20) & 0xFFFF;
                    vertex1_visible = screen_bound < 0x121U;
                }
                vertex2_visible = 0;
                first_two_visible = vertex0_visible | vertex1_visible;
                if ((u32) ((packet->x2 + 0x20) & 0xFFFF) < 0x181U) {
                    screen_bound = (packet->y2 + 0x20) & 0xFFFF;
                    vertex2_visible = screen_bound < 0x121U;
                }
                vertex3_visible = 0;
                first_three_visible = first_two_visible | vertex2_visible;
                if ((u32) ((packet->x3 + 0x20) & 0xFFFF) < 0x181U) {
                    screen_bound = (screen_y3 + 0x20) & 0xFFFF;
                    vertex3_visible = screen_bound < 0x121U;
                }
                any_visible = first_three_visible | vertex3_visible;
                if (any_visible != 0) {
                    sprite->flags = (u16) (sprite->flags & 0x7FFF);
                    scratch->unk_10 += scratch->unk_08;
                    scratch->texture_height += scratch->unk_0C;
                    scratch->texture_height <<= 8;
                    scratch->unk_0C <<= 8;
                    if (scratch->unk_24.unk_24_u16 & 0x100) {
                        packet->clut = (s16) sprite->clut;
                    } else {
                        packet->clut =
                            (s16) (sprite->clut + part->clut);
                    }
                    /* BYTES: A temporary changes the UV store (P20-5b). */
                    *(u16 *)&packet->u0 =
                        (s16) ((u16) scratch->unk_0C + (u16) scratch->unk_08);
                    /* BYTES: A temporary changes the UV store (P20-6b). */
                    *(u16 *)&packet->u1 =
                        (s16) ((u16) scratch->unk_0C + (u16) scratch->unk_10);
                    if (sprite->tpage_abr != 0) {
                        packet->tpage =
                            (u16) (sprite->tpage_abr + (part->tpage & 0xFF9F));
                    } else {
                        packet->tpage =
                            (u16) part->tpage;
                    }
                    /* BYTES: A temporary changes the UV store (P20-7b). */
                    *(u16 *)&packet->u2 =
                        (s16) ((u16) scratch->texture_height | (u16) scratch->unk_08);
                    /* BYTES: A temporary changes the UV store (P20-8b). */
                    *(u16 *)&packet->u3 =
                        (s16) ((u16) scratch->texture_height | (u16) scratch->unk_10);
                    matrix_xx = scratch->composed_matrix.m[0][0];
                    if (matrix_xx >= 0x1800) {
                        scaled_right_u = packet->u3;
                        packet->u3 = (u8) (scaled_right_u + 0xFF);
                        packet->u1 = scaled_right_u;
                    }
                    matrix_yy = scratch->composed_matrix.m[1][1];
                    if (matrix_yy >= 0x1800) {
                        scaled_bottom_v = packet->v3;
                        packet->v3 =
                            (u8) (scaled_bottom_v + 0xFF);
                        packet->v2 = scaled_bottom_v;
                    }
                    if ((s16) packet->x0
                        > (s16) packet->x3) {
                        flipped_right_u = packet->u3;
                        packet->u3 = (u8) (flipped_right_u + 0xFF);
                        packet->u1 = flipped_right_u;
                    }
                    if ((s16) packet->y0
                        > (s16)packet->y3) {
                        flipped_bottom_v = packet->v3;
                        packet->v3 =
                            (u8) (flipped_bottom_v + 0xFF);
                        packet->v2 = flipped_bottom_v;
                    }
                    /* BYTES: Copying zero changes the color clear (P20-9b). */
                    *(u32 *)&packet->r0 = 0;
                    /* BYTES: Copying zero changes the color clear (P20-10b). */
                    *(u32 *)&packet->r1 = 0;
                    color2 = sprite->color.word;
                    /* BYTES: A word copy changes the color store (P20-11b). */
                    *(u32 *)&packet->r2 = color2;
                    color3 = sprite->color.word;
                    setlen(packet, 0xC);
                    packet->code = 0x3C;
                    /* BYTES: A word copy changes the color store (P20-12b). */
                    *(u32 *)&packet->r3 = color3;
                    if ((scratch->unk_24.unk_24_u32 & 0xC) == 0xC) {
                        packet->code = 0x3E;
                    }
                    address_mask = 0xFFFFFF;
                    ot_entry = (scratch->unk_C0 * 4) + scratch->unk_20;
                    packet_header = packet->tag;
                    ot_tag = *ot_entry;
                    packet_tag = (packet_header & 0xFF000000) | (ot_tag & address_mask);
                    packet_address = (u32) packet & address_mask;
                    packet->tag = packet_tag;
                    ot_link = (scratch->unk_C0 * 4) + scratch->unk_20;
                    packet++;
                    *ot_link = (*ot_link & 0xFF000000) | packet_address;
                }
            }
            if ((s8) part->flags < 0) {
                break;
            }
            part++;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet;
}
