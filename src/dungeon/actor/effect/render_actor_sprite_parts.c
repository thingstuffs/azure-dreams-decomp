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

/* SPRITE_PART_LAST occupies the sign bit of the command byte. */
static __inline__ s32 is_last_sprite_part(s8 flags) {
    return flags < 0;
}

/* Project sprite parts into textured quads and link visible quads into the ordering table. */
void draw_actor_sprite_parts(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *sprite,
                             s16 depth_bias) {
    s16 flipped_top_x;
    s16 flipped_bottom_x;
    s16 top_x;
    s16 edge_y;
    s16 bottom_left_x;
    s32 matrix_xx;
    s32 matrix_yy;
    s32 color2;
    s32 color3;
    u32 depth;
    u32 ot_depth;
    SpriteQuadScratch *scratch;
    MATRIX *projection_matrix;
    SpritePartCommand *part;
    GameWork *render_state;
    POLY_GT4 *packet;
    GpuContext *render_root;

    scratch = SPRITE_SCRATCH;
    render_state = &g_game_work;
    render_root = render_state->draw_buffer;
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
    scratch->sort_depth =
        RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue, &scratch->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch->sort_depth;
    projection_matrix = &sprite_projection_matrix;
    projection_matrix->t[2] = depth * 4;
    ot_depth = depth - (depth_bias + 10);
    scratch->sort_depth = ot_depth;
    if (ot_depth < 470U) {
        PushMatrix();
        scratch->screen_origin.point.x -= 160;
        scratch->screen_origin.point.y -= 120;
        scratch->input.vx = render_state->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_state->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_state->view.camera_rotation.parts.viewAngle;
        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz = render_state->view.view_rotation_offset.vz + (sprite->angle_z - scratch->input.vy);
        scratch->angles.vy =
            sprite->angle_y + (((scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1)) - ANGLE_STEP / 2);
        scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;
        RotMatrix(&scratch->angles, &scratch->matrix_D0);
        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = ONE;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);
        part = sprite->source;
        scratch->sprite_flags = sprite->flags;
        for (;;) {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                scratch->uv_u_start = part->data.texture.u0;
                scratch->uv_u_extent = part->data.texture.width;
                if (scratch->uv_u_start + scratch->uv_u_extent >= SPRITE_UV_LIMIT || sprite->angle_z != 0) {
                    scratch->uv_u_extent--;
                }
                scratch->uv_v_start = part->data.texture.v0;
                scratch->uv_v_extent = part->data.texture.height;
                if (scratch->uv_v_start + scratch->uv_v_extent >= SPRITE_UV_LIMIT || sprite->angle_z != 0) {
                    scratch->uv_v_extent--;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    flipped_top_x = (0 - part->offset_x) - scratch->extent_x;
                    flipped_top_x += flipped_top_x / 2;
                    scratch->vertices[0].vx = flipped_top_x;
                    flipped_top_x -= scratch->uv_u_extent + scratch->uv_u_extent / 2;
                    scratch->vertices[1].vx = flipped_top_x;
                    flipped_bottom_x = (0 - part->offset_x) - scratch->extent_x;
                    scratch->vertices[2].vx = flipped_bottom_x;
                    scratch->vertices[3].vx = flipped_bottom_x - scratch->uv_u_extent;
                } else {
                    top_x = part->offset_x -
                            scratch->extent_x;
                    top_x += top_x / 2;
                    scratch->vertices[0].vx = top_x;
                    top_x += scratch->uv_u_extent + scratch->uv_u_extent / 2;
                    scratch->vertices[1].vx = top_x;
                    bottom_left_x = part->offset_x - scratch->extent_x;
                    scratch->vertices[2].vx = bottom_left_x;
                    scratch->vertices[3].vx = bottom_left_x + scratch->uv_u_extent;
                }
                if ((part->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    edge_y = (0 - part->offset_y) - scratch->extent_y;
                    scratch->vertices[1].vy = edge_y;
                    scratch->vertices[0].vy = edge_y;
                    edge_y -= scratch->uv_v_extent;
                    scratch->vertices[3].vy = edge_y;
                    scratch->vertices[2].vy = edge_y;
                } else {
                    edge_y = part->offset_y -
                             scratch->extent_y;
                    scratch->vertices[1].vy = edge_y;
                    scratch->vertices[0].vy = edge_y;
                    edge_y = scratch->uv_v_extent + edge_y;
                    scratch->vertices[3].vy = edge_y;
                    scratch->vertices[2].vy = edge_y;
                }
                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                              &scratch->vertices[3], &scratch->projected_vertices[0].word,
                              &scratch->projected_vertices[1].word, &scratch->projected_vertices[2].word,
                              &scratch->projected_vertices[3].word, &scratch->depth_cue, &scratch->gte_flag);
                packet->x0 = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
                packet->y0 = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
                packet->x1 = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
                packet->y1 = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
                packet->x2 = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
                packet->y2 = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
                packet->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                packet->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
                if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
                    SPRITE_ON_SCREEN(packet->x1, packet->y1) |
                    SPRITE_ON_SCREEN(packet->x2, packet->y2) |
                    SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    scratch->uv_u_extent += scratch->uv_u_start;
                    scratch->uv_v_extent += scratch->uv_v_start;
                    scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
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
                    if (matrix_xx >= SPRITE_UV_TRIM_SCALE) {
                        packet->u1 = packet->u3--;
                    }
                    matrix_yy = scratch->matrix_50.m[1][1];
                    if (matrix_yy >= SPRITE_UV_TRIM_SCALE) {
                        packet->v2 = packet->v3--;
                    }
                    if (packet->x0 > packet->x3) {
                        packet->u1 = packet->u3--;
                    }
                    if (packet->y0 > packet->y3) {
                        packet->v2 = packet->v3--;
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
                    if ((scratch->sprite_flags & SPRITE_SEMI_TRANS) &&
                        (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS)) {
                        packet->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
                    }
                    addPrim(&scratch->ordering_table[scratch->sort_depth], packet);
                    packet++;
                }
            }
            if (is_last_sprite_part(part->flags)) {
                break;
            }
            part++;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet;
}
