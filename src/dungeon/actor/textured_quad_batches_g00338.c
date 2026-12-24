#include "shared/sprite_part_command.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
/* Transforms linked batches of textured quads and submits their primitives. */
#include "dungeon/actor/textured_quad_batches_g00338.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "slus/display_commands.h"
#include "slus.h"

/* Transform and emit linked batches of quad primitives into the rendering buffer. */
s32 transform_linked_quad_batches(struct QuadBatch *initial_batch, ObjectPosition *initial_position,
                                  SpriteFrameState *sprite)
{
    QuadBatch *batch = initial_batch;
    ObjectPosition *position = initial_position;
    SpriteFrameState *params = sprite;
    GameWork *global_addr = &g_game_work;
    QuadBatchScratch *scratch;
    GpuContext *manager;
    POLY_FT4 *packet;
    DisplayCommand **primitive_list;
    SpriteColor *tint;
    DisplayCommand *primitive;
    u32 depth;
    u32 global_value;
    s32 reverse_winding;
    s16 vertex_x;
    s16 vertex_y;
    ObjectNodeHeader *next_batch;

    global_value = global_addr->view.projection_distance;
    scratch = (QuadBatchScratch *)0x1F800000;
    scratch->transform.t[2] = global_value;
    packet = g_game_work.draw_buffer->packetCursor;
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];

    for (;;) {
        quad_batch_callbacks[batch->projection_mode & 1](position, params, scratch);

        primitive_list = batch->commands;
        depth = scratch->unk_C0;
        tint = batch->tints;

        if (depth < 0x1E0U) {
            /* BYTES: the address of ordering_table[depth] loads the base into the other register. */
            scratch->unk_C0 = depth * 4 + (u32)scratch->ordering_table;
            scratch->screen_origin.x -= 0xA0;
            scratch->screen_origin.y -= 0x78;
            PushMatrix();

            scratch->rotation.vx = params->angle_x;
            scratch->rotation.vy = params->angle_y;
            scratch->rotation.vz = params->angle_z;
            scratch->transform.t[0] = params->offset_x;
            scratch->transform.t[1] = params->offset_y;
            scratch->scale.vx = params->scale_x;
            scratch->scale.vy = params->scale_y;
            scratch->scale.vz = 0x1000;

            RotMatrix(&scratch->rotation, &scratch->transform);
            ScaleMatrix(&scratch->transform, &scratch->scale);
            SetTransMatrix(&scratch->transform);
            SetRotMatrix(&scratch->transform);

            primitive = *primitive_list;
            while (primitive != 0) {
                scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz =
                    scratch->vertices[3].vz = 0;

                primitive = (DisplayCommand *)((u32)primitive | 0x80000000U);

                if ((primitive->flags ^ params->flags) & 1) {
                    vertex_x = -primitive->x - params->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                    vertex_x -= primitive->width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
                } else {
                    vertex_x = primitive->x - params->offset_x;
                    scratch->vertices[0].vx = scratch->vertices[2].vx = vertex_x;
                    vertex_x += primitive->width;
                    scratch->vertices[1].vx = scratch->vertices[3].vx = vertex_x;
                }

                if ((primitive->flags ^ params->flags) & 2) {
                    vertex_y = -primitive->y - params->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                    vertex_y -= primitive->height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
                } else {
                    vertex_y = primitive->y - params->offset_y;
                    scratch->vertices[0].vy = scratch->vertices[1].vy = vertex_y;
                    vertex_y += primitive->height;
                    scratch->vertices[2].vy = scratch->vertices[3].vy = vertex_y;
                }

                RotTransPers4(
                    &scratch->vertices[0], &scratch->vertices[1],
                    &scratch->vertices[2], &scratch->vertices[3],
                    (s32 *)&scratch->projected_vertices[0], (s32 *)&scratch->projected_vertices[1],
                    (s32 *)&scratch->projected_vertices[2], (s32 *)&scratch->projected_vertices[3],
                    &scratch->depth_cue, &scratch->gte_flag);

                if ((s8)primitive->flags >= 0 && (primitive->flags & 8)) {
                    reverse_winding = primitive->flags & 4;
                    /* BYTES: Packing the three screen points from their components changes the facing test. */
                    if (NormalClip(
                            *(s32 *)&scratch->projected_vertices[0],
                            *(s32 *)&scratch->projected_vertices[1],
                            *(s32 *)&scratch->projected_vertices[2]) <= 0
                                ? reverse_winding == 0 : reverse_winding != 0) {
                        if (primitive->code == 0x2C) {
                            tint++;
                        }
                        primitive_list++;
                        primitive = *primitive_list;
                        continue;
                    }
                }

                if (primitive->flags & 4) {
                    swap_int_values((s32 *)&scratch->projected_vertices[0], (s32 *)&scratch->projected_vertices[1]);
                    swap_int_values((s32 *)&scratch->projected_vertices[2], (s32 *)&scratch->projected_vertices[3]);
                }

                packet->x0 = scratch->projected_vertices[0].x
                    + scratch->screen_origin.x;
                packet->y0 = scratch->projected_vertices[0].y
                    + scratch->screen_origin.y;
                packet->x1 = scratch->projected_vertices[1].x
                    + scratch->screen_origin.x;
                packet->y1 = scratch->projected_vertices[1].y
                    + scratch->screen_origin.y;
                packet->x2 = scratch->projected_vertices[2].x
                    + scratch->screen_origin.x;
                packet->y2 = scratch->projected_vertices[2].y
                    + scratch->screen_origin.y;
                packet->x3 = scratch->projected_vertices[3].x + scratch->screen_origin.x;
                packet->y3 = scratch->projected_vertices[3].y + scratch->screen_origin.y;

                if ((primitive->code & 0xFC) == 0x2C) {
                    packet = submit_textured_quad((u32 *)scratch->unk_C0, params,
                                                  (SpritePartTexture **)&primitive, packet);
                    multiply_rgb_tint_saturated(&packet[-1].r0, tint);
                    if (primitive == 0) {
                        tint++;
                    }
                } else {
                    packet = emit_gpu_packets((u32 *)scratch->unk_C0, params, &primitive, (u8 *)packet);
                }
                if (primitive == 0) {
                    primitive_list++;
                    primitive = *primitive_list;
                }
            }
            PopMatrix();
        }

        next_batch = NODE_HEADER(batch)->chain_next;
        if (next_batch == 0) {
            break;
        }
        batch = NODE_BODY(next_batch);
        position = next_batch->position;
        params = next_batch->sprite;
    }
    manager = global_addr->draw_buffer;
    manager->packetCursor = packet;
    return 0;
}

/* Fill and submit a textured quad, then advance the primitive and texture cursors. */
void *submit_textured_quad(u32 *ordering_bucket, SpriteFrameState *sprite,
                           SpritePartTexture **texture_cursor, POLY_FT4 *packet) {
    u32 texture_page;
    s8 u_end;
    s8 v_end;
    u8 u_start;
    u8 v_start;
    const SpritePartTexture *bounds;
    SpritePartTexture *texture_entry;
    u16 page_override;

    /* BYTES: Copy the color word before setting the packet command. */
    *(u32 *)&packet->r0 = sprite->color.word;
    SetPolyFT4(packet);
    /* BYTES: Sharing a command pointer across the palette store changes the texture page lookup. */
    packet->clut = (*texture_cursor)->clut;
    page_override = sprite->tpage_abr;
    if (page_override != 0) {
        texture_page = page_override + ((*texture_cursor)->tpage & 0xFF9F);
    } else {
        texture_page = (*texture_cursor)->tpage;
    }
    packet->tpage = texture_page;
    u_start = (*texture_cursor)->u0;
    packet->u0 = packet->u2 = u_start;
    bounds = *texture_cursor;
    u_end = (bounds->u0 + bounds->width) - 1;
    packet->u1 = packet->u3 = u_end;
    v_start = (*texture_cursor)->v0;
    packet->v0 = packet->v1 = v_start;
    bounds = *texture_cursor;

    v_end = (bounds->v0 + bounds->height) - 1;
    packet->v2 = packet->v3 = v_end;
    AddPrim(ordering_bucket, packet);
    texture_entry = *texture_cursor;
    packet++;
    if (texture_entry->flags < 0) {
        *texture_cursor = 0;
    } else {
        *texture_cursor = texture_entry + 1;
    }
    return packet;
}
