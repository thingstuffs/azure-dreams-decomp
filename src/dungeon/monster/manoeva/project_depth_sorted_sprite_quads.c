#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "dungeon/monster/manoeva.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"

/* Projects textured sprite quads and queues visible packets for depth-sorted drawing. */
void project_depth_sorted_sprite_quads(ManoevaTerrainEffectBody *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite, s16 depth_bias) {
    u32 depth;
    u32 sort_depth;
    u32 base_sort_depth;
    GameWork *render_globals = &g_game_work;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext *draw_buffer;
    MATRIX *matrix;
    POLY_FT4 *packet;
    SpritePartTexture *sprite_part;
    s32 scaled_coord;
    s32 biased_view_remainder;
    s32 angle_offset;

    if (effect->base_scale == 0) {
        return;
    }

    draw_buffer = render_globals->draw_buffer;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet = draw_buffer->packetCursor;
    scratch->sort_depth = RotTransPers(
        &scratch->position, &scratch->screen_origin.word, &scratch->depth_cue, &scratch->gte_flag);

    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch->sort_depth;
    base_sort_depth = depth - 6;
    sort_depth = base_sort_depth - depth_bias;
    matrix = &sprite_projection_matrix;
    matrix->t[2] = depth * SPRITE_Z_PER_OTZ;
    scratch->sort_depth = sort_depth;

    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        PushMatrix();
        scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
        scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
        scratch->input.vx = render_globals->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_globals->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_globals->view.camera_rotation.parts.viewAngle;

        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz =
            render_globals->view.view_rotation_offset.vz +
            (sprite->angle_z - scratch->input.vy);
        biased_view_remainder = ((u16)scratch->input.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1);
        angle_offset = sprite->angle_y - ANGLE_STEP / 2;
        scratch->angles.vy = biased_view_remainder + angle_offset;

        scratch->extent_x = scratch->matrix_D0.t[0] =
            sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] =
            sprite->offset_y;
        RotMatrix(&scratch->angles, &scratch->matrix_D0);

        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = ONE;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);

        sprite_part = sprite->source;
        scratch->sprite_flags = sprite->flags;

        for (;;) {
            s32 bottom_y;

            scratch->uv_u_start = sprite_part->rect.u0;
            scratch->uv_v_start = sprite_part->rect.v0;
            scratch->uv_u_extent = sprite_part->rect.width;
            scratch->uv_v_extent = sprite_part->rect.height;

            scaled_coord = (sprite_part->offset_x -
                            (s16)scratch->extent_x) *
                           effect->corner[0].cosine_scale;
            scratch->vertices[0].vx = scaled_coord >> 12;
            scaled_coord = (sprite_part->offset_x -
                            (s16)scratch->extent_x) *
                           effect->corner[2].cosine_scale;
            scratch->vertices[2].vx = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vx +
                            scratch->uv_u_extent) *
                           effect->corner[1].sine_scale;
            scratch->vertices[1].vx = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vx +
                            scratch->uv_u_extent) *
                           effect->corner[3].sine_scale;
            scratch->vertices[3].vx = scaled_coord >> 12;

            scaled_coord = (sprite_part->offset_y -
                            (s16)scratch->extent_y) *
                           effect->corner[0].sine_scale;
            scratch->vertices[0].vy = scaled_coord >> 12;
            scaled_coord = (sprite_part->offset_y -
                            (s16)scratch->extent_y) *
                           effect->corner[1].sine_scale;
            scratch->vertices[1].vy = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vy +
                            scratch->uv_v_extent) *
                           effect->corner[2].sine_scale;
            scratch->vertices[2].vy = scaled_coord >> 12;

            bottom_y = scratch->vertices[0].vy +
                       scratch->uv_v_extent;
            scratch->vertices[3].vy = (bottom_y * effect->corner[3].sine_scale) >> 12;

            RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                          &scratch->vertices[2], &scratch->vertices[3],
                          &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                          &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                          &scratch->depth_cue, &scratch->gte_flag);

            packet->x0 =
                scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
            packet->y0 =
                scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
            packet->x1 =
                scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
            packet->y1 =
                scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
            packet->x2 =
                scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
            packet->y2 =
                scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
            packet->x3 =
                scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
            packet->y3 =
                scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;

            if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
                SPRITE_ON_SCREEN(packet->x1, packet->y1) |
                SPRITE_ON_SCREEN(packet->x2, packet->y2) |
                SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                scratch->uv_u_extent += scratch->uv_u_start;
                scratch->uv_v_extent = (scratch->uv_v_start + scratch->uv_v_extent) << SPRITE_UV_COMPONENT_BITS;
                scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

                packet->clut =
                    sprite->clut + sprite_part->clut;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u0 = scratch->uv_v_start + scratch->uv_u_start;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u1 = scratch->uv_v_start + scratch->uv_u_extent;
                if (sprite->tpage_abr != 0) {
                    packet->tpage =
                        sprite->tpage_abr +
                        (sprite_part->tpage & ~BLEND_MASK);
                } else {
                    packet->tpage = sprite_part->tpage;
                }
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u3 = scratch->uv_v_extent + scratch->uv_u_extent;

                if (packet->u1 == 0) {
                    packet->u1--;
                    packet->u3--;
                }
                if (packet->v2 == 0) {
                    packet->v2--;
                    packet->v3--;
                }

                packet->color.word = sprite->color.word;
                SetPolyFT4(packet);
                if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                    packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
                }

                AddPrim(scratch->ordering_table + scratch->sort_depth,
                        packet);
                packet++;
            }

            if (sprite_part->flags < 0) {
                break;
            }
            sprite_part++;
        }

        PopMatrix();
    }

    render_globals->draw_buffer->packetCursor = packet;
}
