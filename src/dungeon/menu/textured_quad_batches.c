#include "shared/sprite_part_command.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
/* Transforms linked batches of textured quads and submits their primitives. */
#include "dungeon/menu/textured_quad_batches.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "slus/display_commands.h"
#include "slus.h"

/* Transform and emit linked batches of quad primitives into the rendering buffer. */
s32 transform_linked_quad_batches(struct QuadBatch *initial_batch, ObjectPosition *initial_position,
                                  SpriteFrameState *sprite) {
    QuadBatch *batch = initial_batch;
    ObjectPosition *position = initial_position;
    SpriteFrameState *batch_sprite = sprite;
    GameWork *game_work = &g_game_work;
    QuadBatchScratch *scratch;
    GpuContext *draw_buffer;
    POLY_FT4 *packet;
    CommandSlot **primitive_list;
    SpriteColor *tint;
    CommandSlot *primitive;
    u32 depth;
    u32 projection_distance;
    s32 reverse_winding;
    s16 vertex_x;
    s16 vertex_y;
    ObjectNodeHeader *next_batch;

    projection_distance = game_work->view.projection_distance;
    scratch = (QuadBatchScratch *)0x1F800000;
    scratch->transform.t[2] = projection_distance;
    packet = g_game_work.draw_buffer->packetCursor;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        quad_batch_callbacks[batch->projection_mode & 1](position, batch_sprite, scratch);

        primitive_list = batch->commands;
        depth = scratch->order.word;
        tint = batch->tints;

        if (depth < GPU_ORDER_DEPTH_LIMIT) {
            scratch->order.word = depth * 4 + (u32)scratch->ordering_table;
            scratch->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
            scratch->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
            PushMatrix();

            scratch->rotation.vx = batch_sprite->angle_x;
            scratch->rotation.vy = batch_sprite->angle_y;
            scratch->rotation.vz = batch_sprite->angle_z;
            scratch->transform.t[0] = batch_sprite->offset_x;
            scratch->transform.t[1] = batch_sprite->offset_y;
            scratch->scale.vx = batch_sprite->scale_x;
            scratch->scale.vy = batch_sprite->scale_y;
            scratch->scale.vz = ONE;

            RotMatrix(&scratch->rotation, &scratch->transform);
            ScaleMatrix(&scratch->transform, &scratch->scale);
            SetTransMatrix(&scratch->transform);
            SetRotMatrix(&scratch->transform);

            primitive = *primitive_list;
            while (primitive != NULL) {
                scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
                    scratch->vertices[3].vz = 0;

                primitive = COMMAND_SLOT_ADDRESS(primitive);

                if ((primitive->common.flags ^ batch_sprite->flags) & DISPLAY_MIRROR_X) {
                    vertex_x = -primitive->common.x - batch_sprite->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                    vertex_x -= primitive->common.width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
                } else {
                    vertex_x = primitive->common.x - batch_sprite->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                    vertex_x += primitive->common.width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
                }

                if ((primitive->common.flags ^ batch_sprite->flags) & DISPLAY_MIRROR_Y) {
                    vertex_y = -primitive->common.y - batch_sprite->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                    vertex_y -= primitive->common.height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
                } else {
                    vertex_y = primitive->common.y - batch_sprite->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                    vertex_y += primitive->common.height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
                }

                RotTransPers4(
                    &scratch->vertices[0], &scratch->vertices[1],
                    &scratch->vertices[2], &scratch->vertices[3],
                    &scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word,
                    &scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word,
                    &scratch->depth_cue, &scratch->gte_flag);

                if ((s8)primitive->common.flags >= 0 && (primitive->common.flags & DISPLAY_FACING_TEST)) {
                    reverse_winding = primitive->common.flags & DISPLAY_REVERSE_WINDING;
                    /* BYTES: Packing the three screen points from their components changes the facing test. */
                    if (NormalClip(scratch->projected_vertices[0].word, scratch->projected_vertices[1].word,
                                   scratch->projected_vertices[2].word) <= 0
                            ? reverse_winding == 0
                            : reverse_winding != 0) {
                        if (primitive->common.code == GPU_POLY_FT4) {
                            tint++;
                        }
                        primitive_list++;
                        primitive = *primitive_list;
                        continue;
                    }
                }

                if (primitive->common.flags & DISPLAY_REVERSE_WINDING) {
                    swap_int_values(&scratch->projected_vertices[0].word, &scratch->projected_vertices[1].word);
                    swap_int_values(&scratch->projected_vertices[2].word, &scratch->projected_vertices[3].word);
                }

                packet->x0 = scratch->projected_vertices[0].point.x +
                             scratch->screen_origin.point.x;
                packet->y0 = scratch->projected_vertices[0].point.y +
                             scratch->screen_origin.point.y;
                packet->x1 = scratch->projected_vertices[1].point.x +
                             scratch->screen_origin.point.x;
                packet->y1 = scratch->projected_vertices[1].point.y +
                             scratch->screen_origin.point.y;
                packet->x2 = scratch->projected_vertices[2].point.x +
                             scratch->screen_origin.point.x;
                packet->y2 = scratch->projected_vertices[2].point.y +
                             scratch->screen_origin.point.y;
                packet->x3 = scratch->projected_vertices[3].point.x + scratch->screen_origin.point.x;
                packet->y3 = scratch->projected_vertices[3].point.y + scratch->screen_origin.point.y;

                if ((primitive->common.code & GPU_PRIMITIVE_MASK) == GPU_POLY_FT4) {
                    packet = submit_textured_quad(scratch->order.bucket, batch_sprite,
                                                  &primitive, packet);
                    multiply_rgb_tint_saturated(&packet[-1].color.c.r, tint);
                    if (primitive == NULL) {
                        tint++;
                    }
                } else {
                    packet = emit_gpu_packets(scratch->order.bucket, batch_sprite, &primitive, packet);
                }
                if (primitive == NULL) {
                    primitive_list++;
                    primitive = *primitive_list;
                }
            }
            PopMatrix();
        }

        next_batch = NODE_HEADER(batch)->chain_next;
        if (next_batch == NULL) {
            break;
        }
        batch = NODE_BODY(next_batch);
        position = next_batch->position;
        batch_sprite = next_batch->sprite;
    }
    draw_buffer = game_work->draw_buffer;
    draw_buffer->packetCursor = packet;
    return 0;
}

/* Texture a quad from the current display command and queue it; move command_cursor to the next command, or NULL
 * after the last. Return the next packet. */
POLY_FT4 *submit_textured_quad(u32 *ordering_bucket, SpriteFrameState *sprite,
                               CommandSlot **command_cursor, POLY_FT4 *packet) {
    s8 u_end;
    s8 v_end;
    u8 u_start;
    u8 v_start;
    const DisplayCommand *bounds;
    CommandSlot *command;

    packet->color.word = sprite->color.word;
    SetPolyFT4(packet);
    packet->clut = (*command_cursor)->common.texture.clut;
    packet->tpage = sprite->tpage_abr
                        ? sprite->tpage_abr + ((*command_cursor)->common.texture.tpage & ~BLEND_MASK)
                        : (*command_cursor)->common.texture.tpage;
    u_start = (*command_cursor)->common.texture.u0;
    packet->u0 = packet->u2 = u_start;
    bounds = &(*command_cursor)->common;
    u_end = (bounds->texture.u0 + bounds->width) - 1;
    packet->u1 = packet->u3 = u_end;
    v_start = (*command_cursor)->common.texture.v0;
    packet->v0 = packet->v1 = v_start;
    bounds = &(*command_cursor)->common;

    v_end = (bounds->texture.v0 + bounds->height) - 1;
    packet->v2 = packet->v3 = v_end;
    AddPrim(ordering_bucket, packet);
    command = *command_cursor;
    packet++;
    if ((s8)command->common.flags < 0) {
        *command_cursor = NULL;
    } else {
        *command_cursor = command + 1;
    }
    return packet;
}
