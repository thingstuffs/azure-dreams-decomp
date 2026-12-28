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
void project_depth_sorted_sprite_quads(ManoevaTerrainEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite,
    s16 depth_bias)
{
    u32 depth;
    u32 sort_depth;
    u32 biased_depth;
    GameWork *render_globals = &g_game_work;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GpuContext *state;
    MATRIX *matrix;
    POLY_FT4 *packet;
    SpritePartTexture *texture;
    s32 scaled_coord;
    s32 view_angle;
    s32 angle_offset;

    if (effect->base_scale == 0) {
        return;
    }

    state = render_globals->draw_buffer;
    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet = state->packetCursor;
    scratch->sort_depth = RotTransPers(
        &scratch->position, &scratch->screen_origin.word, &scratch->depth_cue, &scratch->gte_flag);

    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch->sort_depth;
    sort_depth = (biased_depth = depth - 6, biased_depth - depth_bias);
    matrix = &sprite_projection_matrix;
    matrix->t[2] = depth * 4;
    scratch->sort_depth = sort_depth;

    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        PushMatrix();
        scratch->screen_origin.point.x -= 0xA0;
        scratch->screen_origin.point.y -= 0x78;
        scratch->input.vx = render_globals->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_globals->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_globals->view.camera_rotation.parts.viewAngle;

        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz =
            render_globals->view.view_rotation_offset.vz +
            (sprite->angle_z - scratch->input.vy);
        view_angle = ((u16)scratch->input.vz + 0x100) & 0x1FF;
        angle_offset = sprite->angle_y - 0x100;
        scratch->angles.vy = view_angle + angle_offset;

        scratch->extent_x = scratch->matrix_D0.t[0] =
            sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] =
            sprite->offset_y;
        RotMatrix(&scratch->angles, &scratch->matrix_D0);

        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = 0x1000;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);

        texture = sprite->source;
        scratch->sprite_flags = sprite->flags;

        for (;;) {
            SVECTOR *vertex_1;
            SVECTOR *vertex_2;
            SVECTOR *vertex_3;
            s32 bottom_y;

            scratch->uv_u_start = texture->u0;
            scratch->uv_v_start = texture->v0;
            scratch->uv_u_extent = texture->width;
            scratch->uv_v_extent = texture->height;

            scaled_coord = (texture->offset_x -
                     (s16)scratch->extent_x) *
                    effect->corner0_scale_x;
            scratch->vertices[0].vx = scaled_coord >> 12;
            scaled_coord = (texture->offset_x -
                     (s16)scratch->extent_x) *
                    effect->corner2_scale_x;
            scratch->vertices[2].vx = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vx +
                     scratch->uv_u_extent) *
                    effect->corner1_scale_xy;
            scratch->vertices[1].vx = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vx +
                     scratch->uv_u_extent) *
                    effect->corner3_scale_xy;
            scratch->vertices[3].vx = scaled_coord >> 12;

            scaled_coord = (texture->offset_y -
                     (s16)scratch->extent_y) *
                    effect->corner0_scale_y;
            scratch->vertices[0].vy = scaled_coord >> 12;
            scaled_coord = (texture->offset_y -
                     (s16)scratch->extent_y) *
                    effect->corner1_scale_xy;
            scratch->vertices[1].vy = scaled_coord >> 12;
            scaled_coord = (scratch->vertices[0].vy +
                     scratch->uv_v_extent) *
                    effect->corner2_scale_y;
            scratch->vertices[2].vy = scaled_coord >> 12;
            vertex_1 = &scratch->vertices[1];
            vertex_2 = &scratch->vertices[2];
            vertex_3 = &scratch->vertices[3];

            bottom_y = scratch->vertices[0].vy +
                            scratch->uv_v_extent;
            scratch->vertices[3].vy = (bottom_y * effect->corner3_scale_xy) >> 12;

            RotTransPers4(&scratch->vertices[0], vertex_1,
                          vertex_2, vertex_3,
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
                scratch->uv_v_extent =
                    (scratch->uv_v_start +
                     scratch->uv_v_extent) << 8;
                scratch->uv_v_start <<= 8;

                packet->clut =
                    sprite->clut + texture->clut;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u0 = scratch->uv_v_start + scratch->uv_u_start;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(u16 *)&packet->u1 = scratch->uv_v_start + scratch->uv_u_extent;
                if (sprite->tpage_abr != 0) {
                    packet->tpage =
                        sprite->tpage_abr +
                        (texture->tpage & (0xFFFF & ~BLEND_MASK));
                } else {
                    packet->tpage = texture->tpage;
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

                /* BYTES: The sprite color and command are written together. Separate members generate four byte stores. */
                *(u32 *)&packet->r0 = sprite->color.word;
                SetPolyFT4(packet);
                if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                    packet->code |= GPU_CODE_SEMI_TRANS;
                }

                AddPrim(scratch->ordering_table + scratch->sort_depth,
                              packet);
                packet++;
            }

            if (texture->flags < 0) {
                break;
            }
            texture++;
        }

        PopMatrix();
    }

    render_globals->draw_buffer->packetCursor = packet;
}
