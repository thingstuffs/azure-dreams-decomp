/* Sprite-group traversal, projection and visible textured-quad submission. */
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "shared/sprite_forward_declarations.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "common.h"
#include "slus/data.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "engine/entity.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/slus_callbacks.h"

#define ANGLE_STEP_MASK 0x1FF

/* Inferred present ownership of the retail zero word. */
s32 sprite_command_depth_scale = 0;

/* set to 0 at entry and again on the "list exhausted" exit path */

/* Projects unhidden sprite groups until the chain ends or the frame packet arena overflows. */
s32 project_sprite_chain(void *group_data, ObjectPosition *position, SpriteFrameState *sprite) {
    void *current_data = group_data;
    SpriteFrameState *current_sprite = sprite;
    ObjectNodeHeader *next_group;

    sprite_command_depth_scale = 0;
    (SPRITE_SCRATCH)->vertex_y_offset = 0;

    for (;;) {
        if (!(current_sprite->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(current_data, position, current_sprite, current_sprite->depth_bias);
            if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor)) {
                return 0;
            }
        }

        next_group = NODE_HEADER(current_data)->chain_next;
        if (next_group == NULL) {
            sprite_command_depth_scale = 0;
            return 0;
        }
        current_data = NODE_BODY(next_group);
        position = next_group->position;
        current_sprite = next_group->sprite;
    }
}

/* Project sprite commands and link visible textured quads into the ordering table. */
void project_sprite_commands(void *body, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias) {
    u32 base_depth;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *render_state = &g_game_work;
    GpuContext *draw_context;
    SpriteQuadPacket *packet;
    SpritePartCommand *command;
    u32 sort_depth;
    SpriteQuadPacket *part_or_packet;
    s32 rotation_y;

    scratch->matrix_D0.t[2] = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[2].vz = 0;
    scratch->vertices[1].vz = 0;
    scratch->vertices[0].vz = 0;
    draw_context = render_state->draw_buffer;
    scratch->ordering_table = &draw_context->orderTag[GPU_ORDER_DEPTH_BASE];

    scratch->position.vx = position->x.w.i;
    scratch->position.vy = position->y.w.i;
    scratch->position.vz = position->z.w.i;
    packet = draw_context->packetCursor;

    scratch->sort_depth = RotTransPers(&scratch->position, &scratch->screen_origin.word, &scratch->depth_cue,
                                       &scratch->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    sprite_projection_matrix.t[2] = scratch->sort_depth * SPRITE_Z_PER_OTZ;
    base_depth = scratch->sort_depth - 10;
    sort_depth = base_depth - depth_bias;
    scratch->sort_depth = sort_depth;
    if (sort_depth < 470U) {
        PushMatrix();

        scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
        scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
        scratch->input.vx = render_state->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_state->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_state->view.camera_rotation.parts.viewAngle;

        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz = render_state->view.view_rotation_offset.vz + (sprite->angle_z - scratch->input.vy);
        rotation_y = sprite->angle_y - 0x100;
        rotation_y += ((u16)scratch->input.vz + 0x100) & ANGLE_STEP_MASK;
        scratch->angles.vy = rotation_y;
        scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;

        RotMatrix(&scratch->angles, &scratch->matrix_D0);
        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = ONE;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(&sprite_projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);

        command = sprite->source;
        scratch->sprite_flags = sprite->flags;

        for (;; command++) {
            if (!(command->flags & SPRITE_PART_CALLBACK)) {
                scratch->uv_u_start = command->data.texture.u0;
                scratch->uv_u_extent = command->data.texture.width;
                if (scratch->uv_u_start + scratch->uv_u_extent >= SPRITE_UV_OVERFLOW_BIT || sprite->angle_z != 0) {
                    scratch->uv_u_extent--;
                }

                scratch->uv_v_start = command->data.texture.v0;
                scratch->uv_v_extent = command->data.texture.height;
                if (scratch->uv_v_start + scratch->uv_v_extent >= SPRITE_UV_OVERFLOW_BIT || sprite->angle_z != 0) {
                    scratch->uv_v_extent--;
                }

                if ((command->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_X) {
                    scratch->vertices[0].vx = scratch->vertices[2].vx = -command->offset_x - scratch->extent_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx - scratch->uv_u_extent;
                } else {
                    scratch->vertices[0].vx = scratch->vertices[2].vx = command->offset_x - scratch->extent_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx + scratch->uv_u_extent;
                }

                if ((command->flags ^ scratch->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    scratch->vertices[0].vy = scratch->vertices[1].vy =
                        scratch->vertex_y_offset + (-command->offset_y - scratch->extent_y);
                    scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy - scratch->uv_v_extent;
                } else {
                    scratch->vertices[0].vy = scratch->vertices[1].vy =
                        scratch->vertex_y_offset + (command->offset_y - scratch->extent_y);
                    scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy + scratch->uv_v_extent;
                }

                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                              &scratch->vertices[2], &scratch->vertices[3],
                              &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                              &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                              &scratch->depth_cue, &scratch->gte_flag);

                packet->xy0.parts.x = scratch->projected_vertices[0].point.x + scratch->screen_origin.point.x;
                packet->xy0.parts.y = scratch->projected_vertices[0].point.y + scratch->screen_origin.point.y;
                packet->xy1.parts.x = scratch->projected_vertices[1].point.x + scratch->screen_origin.point.x;
                packet->xy1.parts.y = scratch->projected_vertices[1].point.y + scratch->screen_origin.point.y;
                packet->xy2.parts.x = scratch->projected_vertices[2].point.x + scratch->screen_origin.point.x;
                packet->xy2.parts.y = scratch->projected_vertices[2].point.y + scratch->screen_origin.point.y;
                packet->xy3.parts.x = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                packet->xy3.parts.y = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;
                if (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                    SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                    u32 scaled_y;

                    packet->tag.len = GPU_POLY_FT4_LENGTH;
                    sprite->flags &= ~SPRITE_OFFSCREEN;

                    scratch->uv_u_extent += scratch->uv_u_start;
                    scratch->uv_v_extent =
                        (scratch->uv_v_extent + scratch->uv_v_start) << SPRITE_UV_COMPONENT_BITS;
                    scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

                    if (scratch->sprite_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + command->clut;
                    }
                    packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
                    packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                    if (sprite->tpage_abr != 0) {
                        packet->tex1.halves.attr = sprite->tpage_abr + (command->tpage & ~BLEND_MASK);
                    } else {
                        packet->tex1.halves.attr = command->tpage;
                    }
                    packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
                    packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;

                    if (scratch->matrix_50.m[0][0] >= SPRITE_UV_TRIM_SCALE) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (scratch->matrix_50.m[1][1] >= SPRITE_UV_TRIM_SCALE) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }
                    if (packet->xy0.parts.x > packet->xy3.parts.x) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (packet->xy0.parts.y > packet->xy3.parts.y) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }

                    sprite->color.c.cd = command->code;
                    if (scratch->sprite_flags & SPRITE_SET_SEMI_TRANS) {
                        if (scratch->sprite_flags & SPRITE_SEMI_TRANS) {
                            sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                        } else {
                            sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                        }
                    }
                    packet->color.word = sprite->color.word;
                    scaled_y = sprite_command_depth_scale * command->offset_y;
                    scratch->depth_offset = -(scaled_y >> 14);
                    if (scratch->depth_offset > 0) {
                        scratch->depth_offset = 0;
                    }

                    if (scratch->sort_depth + scratch->depth_offset < 470U) {
                        addPrim(scratch->ordering_table + scratch->sort_depth + scratch->depth_offset, packet);
                    }
                    packet++;
                }
            } else {
                SpritePartCallback callback = command->data.callback;
                if (callback != NULL) {
                    scratch->depth_offset = scratch->sort_depth;
                    part_or_packet = callback(body, position, sprite, command, packet);
                    if (SPRITE_PART_IS_JUMP(part_or_packet)) {
                        command = SPRITE_PART_JUMP_TARGET(part_or_packet);
                    } else {
                        packet = part_or_packet;
                    }
                    scratch->sort_depth = scratch->depth_offset;
                }
            }
            /* SPRITE_PART_LAST sets the sign bit, including on a redirected command. */
            if ((s8)command->flags < 0) {
                break;
            }
        }

        PopMatrix();
    }

    render_state->draw_buffer->packetCursor = packet;
}
