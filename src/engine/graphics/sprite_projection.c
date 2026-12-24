/* Sprite-group traversal, projection and visible textured-quad submission. */
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "slus/gp_shared_81510.h"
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

/* Inferred present ownership of the retail zero word. */
s32 sprite_command_depth_scale = 0;

/* set to 0 at entry and again on the "list exhausted" exit path */

/* Processes unflagged entries across groups until the stop condition or end of the chain. */

/* Projects unhidden sprite groups until the chain ends or the frame packet arena overflows. */
s32 project_sprite_chain(void *group_data, ObjectPosition *position, SpriteFrameState *sprite, s32 unused)
{
    void *current_data = group_data;
    SpriteFrameState *current_entry = sprite;
    ObjectNodeHeader *next_group;

    sprite_command_depth_scale = 0;
    (SPRITE_SCRATCH)->vertex_y_offset = 0;

    for (;;) {
        if (!(current_entry->flags & SPRITE_HIDDEN)) {
            project_sprite_commands(current_data, position, current_entry, current_entry->depth_bias);
            if (is_frame_packet_arena_overflowed(g_game_work.draw_buffer->packetCursor)) {
                return 0;
            }
        }

        next_group = NODE_HEADER(current_data)->chain_next;
        if (next_group == 0) {
            sprite_command_depth_scale = 0;
            return 0;
        }
        current_data = NODE_BODY(next_group);
        position = next_group->position;
        current_entry = next_group->sprite;
    }
}

/* The attachment callback as this renderer calls it: its result is read as a word (positive: the physical
 * address of the command to resume at; otherwise the next free packet). */
typedef s32 (*SpritePartCallbackWord)(void *, ObjectPosition *, SpriteFrameState *, SpritePartCommand *, SpriteQuadPacket *);


/* Project sprite commands and link visible textured quads into the ordering table. */
void project_sprite_commands(void *context, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    u32 base_depth;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    GameWork *render_state = &g_game_work;
    GpuContext *draw_context;
    SpriteQuadPacket *packet;
    SpritePartCommand *command;
    u32 sort_depth;
    s32 callback_result;
    s32 rotation_y;
    u8 uv_start;
    u8 uv_extent;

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

    scratch->sort_depth = RotTransPers(&scratch->position, (s32 *)&scratch->screen_origin, &scratch->depth_cue,
                                       &scratch->gte_flag);
    sprite->flags |= SPRITE_OFFSCREEN;
    sprite_projection_matrix.t[2] = scratch->sort_depth * 4;
    base_depth = scratch->sort_depth - 10;
    sort_depth = base_depth - depth_bias;
    scratch->sort_depth = sort_depth;
    if (sort_depth < 0x1D6U) {
        PushMatrix();

        scratch->screen_origin.x -= 0xA0;
        scratch->screen_origin.y -= 0x78;
        scratch->input.vx = render_state->view.camera_rotation.parts.camera_rotation_x;
        scratch->input.vy = render_state->view.camera_rotation.parts.camera_rotation_y;
        scratch->input.vz = render_state->view.camera_rotation.parts.viewAngle;

        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz = render_state->view.view_rotation_offset.vz + (sprite->angle_z - scratch->input.vy);
        rotation_y = sprite->angle_y - 0x100;
        rotation_y += ((u16)scratch->input.vz + 0x100) & 0x1FF;
        scratch->angles.vy = rotation_y;
        scratch->extent_x = scratch->matrix_D0.t[0] = sprite->offset_x;
        scratch->extent_y = scratch->matrix_D0.t[1] = sprite->offset_y;

        RotMatrix(&scratch->angles, &scratch->matrix_D0);
        scratch->input.vx = sprite->scale_x;
        scratch->input.vy = sprite->scale_y;
        scratch->input.vz = 0x1000;
        ScaleMatrix(&scratch->matrix_D0, &scratch->input);
        CompMatrix(&sprite_projection_matrix, &scratch->matrix_D0, &scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);

        command = sprite->source;
        scratch->sprite_flags = sprite->flags;

        do {
            if (!(command->flags & 0x20)) {
                uv_start = command->data.texture.u0;
                scratch->uv_u_start = uv_start;
                uv_extent = command->data.texture.width;
                scratch->uv_u_extent = uv_extent;
                if ((uv_start + uv_extent >= 0x100) || sprite->angle_z != 0) {
                    scratch->uv_u_extent = uv_extent - 1;
                }

                uv_start = command->data.texture.v0;
                scratch->uv_v_start = uv_start;
                uv_extent = command->data.texture.height;
                scratch->uv_v_extent = uv_extent;
                if ((uv_start + uv_extent >= 0x100) || sprite->angle_z != 0) {
                    scratch->uv_v_extent = uv_extent - 1;
                }

                if ((command->flags ^ scratch->sprite_flags) & 1) {
                    scratch->vertices[0].vx = scratch->vertices[2].vx = -command->offset_x - scratch->extent_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx - scratch->uv_u_extent;
                } else {
                    scratch->vertices[0].vx = scratch->vertices[2].vx = command->offset_x - scratch->extent_x;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = scratch->vertices[0].vx + scratch->uv_u_extent;
                }

                if ((command->flags ^ scratch->sprite_flags) & 2) {
                    scratch->vertices[0].vy = scratch->vertices[1].vy = scratch->vertex_y_offset + (-command->offset_y - scratch->extent_y);
                    scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy - scratch->uv_v_extent;
                } else {
                    scratch->vertices[0].vy = scratch->vertices[1].vy = scratch->vertex_y_offset + (command->offset_y - scratch->extent_y);
                    scratch->vertices[2].vy = scratch->vertices[3].vy = scratch->vertices[0].vy + scratch->uv_v_extent;
                }

                RotTransPers4(&scratch->vertices[0], &scratch->vertices[1],
                    &scratch->vertices[2], &scratch->vertices[3],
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
                if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
                    SPRITE_ON_SCREEN(packet->x1, packet->y1) |
                    SPRITE_ON_SCREEN(packet->x2, packet->y2) |
                    SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
                    packet->tag.len = 9;
                    sprite->flags &= ~SPRITE_OFFSCREEN;

                    scratch->uv_u_extent += scratch->uv_u_start;
                    scratch->uv_v_extent =
                        (scratch->uv_v_extent + scratch->uv_v_start) << 8;
                    scratch->uv_v_start <<= 8;

                    if (scratch->sprite_flags & 0x100) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + command->clut;
                    }
                    packet->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
                    packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                    if (sprite->tpage_abr != 0) {
                        packet->tex1.halves.attr = sprite->tpage_abr + (command->tpage & 0xFF9F);
                    } else {
                        packet->tex1.halves.attr = command->tpage;
                    }
                    packet->tex2.halves.uv = scratch->uv_v_extent | scratch->uv_u_start;
                    packet->tex3.halves.uv = scratch->uv_v_extent | scratch->uv_u_extent;

                    if (scratch->matrix_50.m[0][0] >= 0x1800) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (scratch->matrix_50.m[1][1] >= 0x1800) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }
                    if (packet->x0 > packet->x3) {
                        packet->tex1.bytes.u = packet->tex3.bytes.u--;
                    }
                    if (packet->y0 > packet->y3) {
                        packet->tex2.bytes.v = packet->tex3.bytes.v--;
                    }

                    sprite->color.c.code = command->code;
                    if (scratch->sprite_flags & 8) {
                        if (scratch->sprite_flags & 4) {
                            sprite->color.c.code |= 2;
                        } else {
                            sprite->color.c.code &= 0xFD;
                        }
                    }
                    packet->color.word = sprite->color.word;
                    scratch->depth_offset = -((u32)(sprite_command_depth_scale * command->offset_y) >> 14);
                    if (scratch->depth_offset > 0) {
                        scratch->depth_offset = 0;
                    }

                    if (scratch->sort_depth + scratch->depth_offset < 0x1D6U) {
                        addPrim(scratch->ordering_table + scratch->sort_depth + scratch->depth_offset, packet);
                    }
                    packet++;
                }
            } else {
                SpritePartCallbackWord callback = (SpritePartCallbackWord)command->data.callback;
                if (callback != 0) {
                    scratch->depth_offset = scratch->sort_depth;
                    callback_result = callback(context, position, sprite, command, packet);
                    if (callback_result > 0) {
                        command = (SpritePartCommand *)(callback_result | 0x80000000U);
                    } else {
                        packet = (SpriteQuadPacket *)callback_result;
                    }
                    scratch->sort_depth = scratch->depth_offset;
                }
            }
        } while ((s8)(command++)->flags >= 0);

        PopMatrix();
    }

    render_state->draw_buffer->packetCursor = packet;
}
