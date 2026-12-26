#include "shared/sprite_part_command.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"

#include "common.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/effect.h"
#include "engine/graphics/sprite_scratch.h"



/* Project sprite parts into textured quads and link visible quads into the ordering table. */
void render_actor_sprite_parts(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    s16 flipped_left_x;
    s16 flipped_bottom_x;
    s16 left_x;
    s16 edge_y;
    s16 bottom_left_x;
    s32 matrix_xx;
    s32 matrix_yy;
    s32 color2;
    s32 color3;
    u32 width;
    u32 flipped_width;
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
    SpriteQuadScratch *scratch;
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

    scratch = SPRITE_SCRATCH;
    render_state = &g_game_work;
    render_root = g_game_work.draw_buffer;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->ordering_table = &render_root->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet = (POLY_GT4 *)render_root->packetCursor;
    scratch->sort_depth = RotTransPers(&scratch->position, (s32 *)&scratch->screen_origin, &scratch->depth_cue, &scratch->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch->sort_depth;
    projection_matrix = &sprite_projection_matrix;
    projection_matrix->t[2] = depth * 4;
    ot_depth = depth - (depth_bias + 0xA);
    scratch->sort_depth = ot_depth;
    if (ot_depth < 0x1D6U) {
        PushMatrix();
        angles = &scratch->angles;
        scratch->screen_origin.x -= 0xA0;
        scratch->screen_origin.y -= 0x78;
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
        rotation_z = (u16)render_state->view.view_rotation_offset.vz;
        rotation_delta -= camera_y;
        rotation_z += rotation_delta;
        scratch->angles.vz = rotation_z;
        rotation_y = sprite->angle_y - 0x100;
        rotation_y += ((u16) scratch->input.vz + 0x100) & 0x1FF;
        scratch->angles.vy = rotation_y;
        scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
        RotMatrix(angles, &scratch->matrix_D0);
        scratch->input.vx = sprite->scale_x;
        scale_y = sprite->scale_y;
        scratch->input.vz = 0x1000;
        scratch->input.vy = scale_y;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);
        part = sprite->source;
        scratch->sprite_flags = sprite->flags;
        for (;;) {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                part_u = part->data.texture.u0;
                scratch->uv_u_start = part_u;
                part_width = part->data.texture.width;
                scratch->uv_u_extent = part_width;
                if (((part_u + part_width) >= 0x100) || (sprite->angle_z != 0)) {
                    scratch->uv_u_extent = part_width - 1;
                }
                part_v = part->data.texture.v0;
                scratch->uv_v_start = part_v;
                part_height = part->data.texture.height;
                scratch->uv_v_extent = part_height;
                if (((part_v + part_height) >= 0x100) || (sprite->angle_z != 0)) {
                    scratch->uv_v_extent = part_height - 1;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    flipped_left_x = (0 - part->offset_x) - scratch->extent_x;
                    flipped_width = scratch->uv_u_extent;
                    flipped_left_x += flipped_left_x / 2;
                    scratch->vertices[0].vx = flipped_left_x;
                    flipped_left_x -= scratch->uv_u_extent + (s32) flipped_width / 2;
                    scratch->vertices[1].vx = flipped_left_x;
                    flipped_bottom_x = (0 - part->offset_x) - scratch->extent_x;
                    scratch->vertices[2].vx = flipped_bottom_x;
                    scratch->vertices[3].vx = flipped_bottom_x - scratch->uv_u_extent;
                } else {
                    left_x = part->offset_x
                        - scratch->extent_x;
                    width = scratch->uv_u_extent;
                    left_x += left_x / 2;
                    scratch->vertices[0].vx = left_x;
                    left_x += scratch->uv_u_extent + (s32) width / 2;
                    scratch->vertices[1].vx = left_x;
                    bottom_left_x = part->offset_x - scratch->extent_x;
                    scratch->vertices[2].vx = bottom_left_x;
                    scratch->vertices[3].vx = bottom_left_x + scratch->uv_u_extent;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    edge_y = (0 - part->offset_y)
                        - scratch->extent_y;
                    scratch->vertices[1].vy = edge_y;
                    scratch->vertices[0].vy = edge_y;
                    edge_y -= scratch->uv_v_extent;
                    scratch->vertices[3].vy = edge_y;
                    scratch->vertices[2].vy = edge_y;
                } else {
                    edge_y = part->offset_y
                        - scratch->extent_y;
                    scratch->vertices[1].vy = edge_y;
                    scratch->vertices[0].vy = edge_y;
                    edge_y = scratch->uv_v_extent + edge_y;
                    scratch->vertices[3].vy = edge_y;
                    scratch->vertices[2].vy = edge_y;
                }
                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                    (s32 *)&scratch->projected_vertices[0], (s32 *)&scratch->projected_vertices[1],
                    (s32 *)&scratch->projected_vertices[2], (s32 *)&scratch->projected_vertices[3],
                    &scratch->depth_cue, &scratch->gte_flag);
                packet->x0 = scratch->projected_vertices[0].x + scratch->screen_origin.x;
                packet->y0 = scratch->projected_vertices[0].y + scratch->screen_origin.y;
                packet->x1 = scratch->projected_vertices[1].x + scratch->screen_origin.x;
                packet->y1 = scratch->projected_vertices[1].y + scratch->screen_origin.y;
                packet->x2 = scratch->projected_vertices[2].x + scratch->screen_origin.x;
                packet->y2 = scratch->projected_vertices[2].y + scratch->screen_origin.y;
                packet->x3 = scratch->projected_vertices[3].x + scratch->screen_origin.x;
                packet->y3 = scratch->projected_vertices[3].y + scratch->screen_origin.y;
                if (SPRITE_ON_SCREEN(packet->x0, packet->y0)
                    | SPRITE_ON_SCREEN(packet->x1, packet->y1)
                    | SPRITE_ON_SCREEN(packet->x2, packet->y2)
                    | SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    scratch->uv_u_extent += scratch->uv_u_start;
                    scratch->uv_v_extent += scratch->uv_v_start;
                    scratch->uv_v_extent <<= 8;
                    scratch->uv_v_start <<= 8;
                    if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                        packet->clut = sprite->clut;
                    } else {
                        packet->clut =
                            (sprite->clut + part->clut);
                    }
                    /* BYTES: A temporary changes the UV store. */
                    *(u16 *)&packet->u0 =
                        scratch->uv_v_start + scratch->uv_u_start;
                    /* BYTES: A temporary changes the UV store. */
                    *(u16 *)&packet->u1 =
                        scratch->uv_v_start + scratch->uv_u_extent;
                    if (sprite->tpage_abr != 0) {
                        packet->tpage =
                            (sprite->tpage_abr + (part->tpage & ~BLEND_MASK));
                    } else {
                        packet->tpage =
                            part->tpage;
                    }
                    /* BYTES: A temporary changes the UV store. */
                    *(u16 *)&packet->u2 =
                        scratch->uv_v_extent | scratch->uv_u_start;
                    /* BYTES: A temporary changes the UV store. */
                    *(u16 *)&packet->u3 =
                        scratch->uv_v_extent | scratch->uv_u_extent;
                    matrix_xx = scratch->matrix_50.m[0][0];
                    if (matrix_xx >= 0x1800) {
                        scaled_right_u = packet->u3; packet->u3 += 0xFF;
                        packet->u1 = scaled_right_u;
                    }
                    matrix_yy = scratch->matrix_50.m[1][1];
                    if (matrix_yy >= 0x1800) {
                        scaled_bottom_v = packet->v3; packet->v3 += 0xFF;
                        packet->v2 = scaled_bottom_v;
                    }
                    if (packet->x0 > packet->x3) {
                        flipped_right_u = packet->u3; packet->u3 += 0xFF;
                        packet->u1 = flipped_right_u;
                    }
                    if (packet->y0 > packet->y3) {
                        flipped_bottom_v = packet->v3; packet->v3 += 0xFF;
                        packet->v2 = flipped_bottom_v;
                    }
                    /* BYTES: Copying zero changes the color clear. */
                    *(u32 *)&packet->r0 = 0;
                    /* BYTES: Copying zero changes the color clear. */
                    *(u32 *)&packet->r1 = 0;
                    color2 = sprite->color.word;
                    /* BYTES: A word copy changes the color store. */
                    *(u32 *)&packet->r2 = color2;
                    color3 = sprite->color.word;
                    setlen(packet, GPU_POLY_GT4_LENGTH);
                    packet->code = GPU_POLY_GT4;
                    /* BYTES: A word copy changes the color store. */
                    *(u32 *)&packet->r3 = color3;
                    if ((scratch->sprite_flags & SPRITE_SEMI_TRANS) && (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS)) {
                        packet->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
                    }
                    addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
                    packet++;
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
