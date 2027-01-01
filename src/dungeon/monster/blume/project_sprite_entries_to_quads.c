#include "shared/gpu_packets.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/blume/project_sprite_entries_to_quads.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/monster/blume.h"
#include "dungeon/monster/blume/fading_motion.h"
#include "dungeon/effect/shaded_quad_scratch.h"

/* Include the last texel, backing up one more when the end crosses the page. */
#define SET_BLUME_UV_END(extent, start) { \
    (extent) += (start) - 1;              \
    if ((extent) & BLUME_UV_CARRY) {      \
        (extent)--;                       \
    }                                     \
}

/*
 * Projects flipped sprite quads with depth and screen checks, dispatches custom drawing entries,
 * and queues packets. The spell attaches the sprite commands to this same
 * fading body. The motion callback shrinks its width and increases its height.
 */
void project_sprite_entries_to_quads(BlumeFadingMotionBody *effect, ObjectPosition *position, SpriteFrameState *sprite,
                                     s16 depth_bias) {
    u32 depth;
    GpuContext *draw_buffer;
    SpritePartCallback draw_callback;
    SpritePartCommand *part_cmd;
    GameWork *render_state;
    SpriteQuadPacket *packet;
    ShadedQuadScratch *scratch_page;

    scratch_page = SHADED_QUAD_SCRATCH;

    draw_buffer = g_game_work.draw_buffer;
    scratch_page->local_matrix.t[2] = 0;
    scratch_page->vertices[3].vz = 0;
    scratch_page->vertices[2].vz = 0;
    scratch_page->vertices[1].vz = 0;
    scratch_page->vertices[0].vz = 0;
    scratch_page->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch_page->position.vx = position->x.w.i;
    scratch_page->position.vy = position->y.w.i;
    scratch_page->position.vz = position->z.w.i;
    packet = draw_buffer->packetCursor;
    render_state = &g_game_work;
    scratch_page->ot_index = RotTransPers(&scratch_page->position, &scratch_page->screen_origin.word,
                                          &scratch_page->depth_cue, &scratch_page->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    depth = scratch_page->ot_index;
    sprite_projection_matrix.t[2] = depth * SPRITE_Z_PER_OTZ;
    scratch_page->ot_index = depth - BLUME_NEAR_DEPTH;
    scratch_page->ot_index -= depth_bias;

    if (scratch_page->ot_index < BLUME_DEPTH_COUNT) {
        s16 rotation_y;

        PushMatrix();
        scratch_page->screen_origin.point.x -= BLUME_CENTER_X;
        scratch_page->screen_origin.point.y -= BLUME_CENTER_Y;

        /* The scale vector holds the camera angles until RotMatrix. */
        scratch_page->scale.vx = render_state->view.camera_rotation.parts.camera_rotation_x;
        scratch_page->scale.vy = render_state->view.camera_rotation.parts.camera_rotation_y;
        scratch_page->scale.vz = render_state->view.camera_rotation.parts.viewAngle;

        /* Turn the spell relative to the camera before applying its scale. */
        scratch_page->angles.vx = sprite->angle_x;
        scratch_page->angles.vz =
            render_state->view.view_rotation_offset.vz + (sprite->angle_z - scratch_page->scale.vy);

        /* Only the heading within the nearest facing sector changes the tilt. */
        rotation_y = sprite->angle_y - ANGLE_STEP / 2;
        rotation_y += (scratch_page->scale.vz + ANGLE_STEP / 2) & (ANGLE_STEP - 1);
        scratch_page->angles.vy = rotation_y;

        scratch_page->sprite_offset_x = scratch_page->local_matrix.t[0] = sprite->offset_x;
        scratch_page->sprite_offset_y = scratch_page->local_matrix.t[1] = sprite->offset_y;
        RotMatrix(&scratch_page->angles, &scratch_page->local_matrix);
        scratch_page->scale.vx = sprite->scale_x;
        scratch_page->scale.vy = sprite->scale_y;
        scratch_page->scale.vz = ONE;
        ScaleMatrix(&scratch_page->local_matrix, &scratch_page->scale);
        CompMatrix(&sprite_projection_matrix, &scratch_page->local_matrix, &scratch_page->composed_matrix);
        SetTransMatrix(&scratch_page->composed_matrix);
        SetRotMatrix(&scratch_page->composed_matrix);

        part_cmd = sprite->source;
        scratch_page->render_flags = sprite->flags;
        for (;;) {
            if (!(part_cmd->flags & SPRITE_PART_CALLBACK)) {
                s16 x_edge, edge_x_13;
                s16 y_edge, edge_y_23;

                scratch_page->uv_u_start = part_cmd->data.texture.u0;
                scratch_page->uv_v_start = part_cmd->data.texture.v0;
                scratch_page->uv_u_extent = part_cmd->data.texture.width;
                scratch_page->uv_v_extent = part_cmd->data.texture.height;

                if ((part_cmd->flags ^ scratch_page->render_flags) & SPRITE_PART_FLIP_X) {
                    x_edge = -(-effect->width / 2) - scratch_page->sprite_offset_x;
                    scratch_page->vertices[0].vx = scratch_page->vertices[2].vx = x_edge;
                    edge_x_13 = x_edge - effect->width;
                } else {
                    u32 width;

                    x_edge = -effect->width / 2 - scratch_page->sprite_offset_x;
                    scratch_page->vertices[0].vx = scratch_page->vertices[2].vx = x_edge;
                    width = (u16)effect->width;
                    edge_x_13 = x_edge + width;
                }
                scratch_page->vertices[1].vx = scratch_page->vertices[3].vx = edge_x_13;

                if ((part_cmd->flags ^ scratch_page->render_flags) & SPRITE_PART_FLIP_Y) {
                    y_edge = effect->height - scratch_page->sprite_offset_y;
                    scratch_page->vertices[0].vy = scratch_page->vertices[1].vy = y_edge;
                    edge_y_23 = y_edge - effect->height;
                    scratch_page->vertices[2].vy = scratch_page->vertices[3].vy = edge_y_23;
                } else {
                    y_edge = -effect->height - scratch_page->sprite_offset_y;
                    scratch_page->vertices[0].vy = scratch_page->vertices[1].vy = y_edge;
                    edge_y_23 = y_edge + effect->height;
                    scratch_page->vertices[2].vy = scratch_page->vertices[3].vy = edge_y_23;
                }

                RotTransPers4(&scratch_page->vertices[0], &scratch_page->vertices[1],
                              &scratch_page->vertices[2], &scratch_page->vertices[3],
                              &scratch_page->projected_vertices[0].word,
                              &scratch_page->projected_vertices[1].word,
                              &scratch_page->projected_vertices[2].word,
                              &scratch_page->projected_vertices[3].word,
                              &scratch_page->depth_cue, &scratch_page->gte_flag);
                packet->xy0.parts.x = scratch_page->projected_vertices[0].point.x + scratch_page->screen_origin.point.x;
                packet->xy0.parts.y = scratch_page->projected_vertices[0].point.y + scratch_page->screen_origin.point.y;
                packet->xy1.parts.x = scratch_page->projected_vertices[1].point.x + scratch_page->screen_origin.point.x;
                packet->xy1.parts.y = scratch_page->projected_vertices[1].point.y + scratch_page->screen_origin.point.y;
                packet->xy2.parts.x = scratch_page->projected_vertices[2].point.x + scratch_page->screen_origin.point.x;
                packet->xy2.parts.y = scratch_page->projected_vertices[2].point.y + scratch_page->screen_origin.point.y;
                packet->xy3.parts.x = scratch_page->projected_vertices[3].point.x + scratch_page->screen_origin.point.x;
                packet->xy3.parts.y = scratch_page->projected_vertices[3].point.y + scratch_page->screen_origin.point.y;

                if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                    packet->tag.len = GPU_POLY_FT4_LENGTH;
                    sprite->flags &= ~SPRITE_OFFSCREEN;
                    SET_BLUME_UV_END(scratch_page->uv_u_extent, scratch_page->uv_u_start);
                    SET_BLUME_UV_END(scratch_page->uv_v_extent, scratch_page->uv_v_start);
                    scratch_page->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
                    scratch_page->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                    if (scratch_page->render_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + part_cmd->clut;
                    }
                    packet->tex0.halves.uv = scratch_page->uv_v_start + scratch_page->uv_u_start;
                    packet->tex1.halves.uv = scratch_page->uv_v_start + scratch_page->uv_u_extent;
                    if (sprite->tpage_abr != 0) {
                        packet->tex1.halves.attr = (part_cmd->tpage & ~BLEND_MASK) + sprite->tpage_abr;
                    } else {
                        packet->tex1.halves.attr = part_cmd->tpage;
                    }
                    packet->tex2.halves.uv = scratch_page->uv_v_extent | scratch_page->uv_u_start;
                    packet->tex3.halves.uv = scratch_page->uv_v_extent | scratch_page->uv_u_extent;
                    /* Copy the old edge byte before shortening corner 3. */
                    if (packet->xy0.parts.x > packet->xy3.parts.x) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (packet->xy0.parts.y > packet->xy3.parts.y) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }

                    sprite->color.c.cd = part_cmd->code;
                    if (scratch_page->render_flags & SPRITE_SET_SEMI_TRANS) {
                        if (scratch_page->render_flags & SPRITE_SEMI_TRANS) {
                            sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                        } else {
                            sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                        }
                    }
                    packet->color.word = sprite->color.word;
                    addPrim(&scratch_page->ordering_table[scratch_page->ot_index], packet);
                    packet++;
                }
            } else {
                draw_callback = part_cmd->data.callback;
                if (draw_callback != NULL) {
                    packet = draw_callback(effect, position, sprite, part_cmd, packet);
                }
            }
            if ((s8)part_cmd->flags < 0) {
                break;
            }
            part_cmd++;
        }
        PopMatrix();
    }
    render_state->draw_buffer->packetCursor = packet;
}
