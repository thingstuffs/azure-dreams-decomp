#include "shared/sprite_frame_state.h"
/* Depth biased sprite rendering. */
#include "dungeon/effect/sprite_shadows.h"
#include "dungeon/level.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/graphics/sprite_scratch.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_part_command.h"

/* Draw each tracked owner's sprite flattened on the terrain below it, as its shadow; owners off screen are skipped. */
s32 draw_sprite_shadows(TrackedSpriteEffect *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    GameWork *game_work = &g_game_work;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    scratch->angles.vx = -game_work->view.camera_rotation.parts.camera_rotation_x;
    scratch->angles.vy = -game_work->view.camera_rotation.parts.camera_rotation_y;
    scratch->angles.vz = game_work->view.view_rotation_offset.vz;

    for (;;) {
        ObjectNodeHeader *object = body->owner;
        SpriteFrameState *sprite = object->sprite;

        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            ObjectPosition *coord = object->position;
            u16 world_x = coord->x.w.i;
            u16 world_y = coord->y.w.i;
            s16 ground_height = sample_terrain_surface_height(world_x, world_y, coord->z.w.i);
            draw_sprite_shadow(coord, sprite, ground_height, 0);
            if (is_frame_packet_arena_overflowed(game_work->draw_buffer->packetCursor) != 0) {
                break;
            }
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == NULL) {
            break;
        }
        body = NODE_BODY(next_node);
    }
    return 0;
}

/* Draws the sprite's shadow on the plane shadow_z, smaller the higher the sprite is; depth_bias shifts its drawing
 * order. */
void draw_sprite_shadow(ObjectPosition *position, SpriteFrameState *sprite, s16 shadow_z, s32 depth_bias) {
    SpriteQuadScratch *scratch_view = SPRITE_SCRATCH;
    GameWork *game_work;
    MATRIX *projection_matrix;
    SpriteQuadPacket *packet;
    PriorityAndQuad *change;
    SpritePartCommand *part;
    GpuContext *draw_buffer;
    u32 biased_depth;
    u32 ot_index;
    s32 scale;
    s32 clamped_scale;
    s32 uv_word;
    s16 coord_x;
    s16 coord_y;
    s16 base_z;
    u32 projected_depth;

    draw_buffer = g_game_work.draw_buffer;
    packet = draw_buffer->packetCursor;
    scratch_view->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch_view->matrix_D0.t[2] = 0;
    scratch_view->matrix_D0.t[1] = 0;
    scratch_view->matrix_D0.t[0] = 0;
    scratch_view->vertices[3].vz = 0;
    scratch_view->vertices[2].vz = 0;
    scratch_view->vertices[1].vz = 0;
    scratch_view->vertices[0].vz = 0;

    part = sprite->source;
    scratch_view->sprite_flags = sprite->flags;
    scratch_view->position.vx = position->x.w.i;
    game_work = &g_game_work;
    scratch_view->position.vy = position->y.w.i;
    scratch_view->position.vz = shadow_z;

    projected_depth = RotTransPers(&scratch_view->position, &scratch_view->screen_origin.word,
                                   &scratch_view->depth_cue, &scratch_view->gte_flag);
    scratch_view->sort_depth = projected_depth;
    projection_matrix = &sprite_projection_matrix;
    projection_matrix->t[2] = projected_depth * SPRITE_Z_PER_OTZ;
    biased_depth = projected_depth - 7;
    ot_index = biased_depth - depth_bias;
    scratch_view->sort_depth = ot_index;

    if (ot_index < GPU_ORDER_DEPTH_LIMIT) {
        PushMatrix();

        base_z = scratch_view->position.vz;
        scratch_view->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
        scratch_view->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
        scale = ((position->z.w.i - base_z) << 5) + ONE;
        scratch_view->input.vz = scale;
        if (scale < 0) {
            scratch_view->input.vz = 0;
        }

        clamped_scale = scratch_view->input.vz;
        scratch_view->input.vx = clamped_scale;
        scratch_view->input.vy = clamped_scale / 2;
        RotMatrix(&scratch_view->angles, &scratch_view->matrix_D0);

        CompMatrix(projection_matrix, &scratch_view->matrix_D0, &scratch_view->matrix_50);
        ScaleMatrix(&scratch_view->matrix_50, &scratch_view->input);

        scratch_view->input.vx = sprite->scale_x;
        scratch_view->input.vy = sprite->scale_y;
        scratch_view->input.vz = ONE;
        ScaleMatrix(&scratch_view->matrix_50, &scratch_view->input);
        SetTransMatrix(&scratch_view->matrix_50);
        SetRotMatrix(&scratch_view->matrix_50);

        for (;; part++) {
            s8 flags;

            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                u16 projected_y3;
                u16 origin_dy;
                s32 bottom_right_uv;
                s32 u_right;
                s32 x3;
                s32 bottom_left_uv;
                s32 u_left;
                s32 x0;

                scratch_view->uv_u_start = part->data.texture.u0;
                scratch_view->uv_v_start = part->data.texture.v0;
                scratch_view->uv_u_extent = part->data.texture.width;
                scratch_view->uv_v_extent = part->data.texture.height;
                change = (PriorityAndQuad *)packet;
                SetPriority(&change->priority, 0, 0);
                AddPrim(scratch_view->ordering_table + scratch_view->sort_depth, &change->priority);
                packet = &change->quad;

                if ((part->flags ^ scratch_view->sprite_flags) & SPRITE_PART_FLIP_X) {
                    coord_x = -part->offset_x;
                    scratch_view->vertices[0].vx = scratch_view->vertices[2].vx = coord_x;
                    coord_x -= scratch_view->uv_u_extent;
                    scratch_view->vertices[1].vx = scratch_view->vertices[3].vx = coord_x;
                } else {
                    coord_x = part->offset_x;
                    scratch_view->vertices[0].vx = scratch_view->vertices[2].vx = coord_x;
                    coord_x += scratch_view->uv_u_extent;
                    scratch_view->vertices[1].vx = scratch_view->vertices[3].vx = coord_x;
                }

                if ((part->flags ^ scratch_view->sprite_flags) & SPRITE_PART_FLIP_Y) {
                    coord_y = -part->offset_y;
                    scratch_view->vertices[0].vy = scratch_view->vertices[1].vy = coord_y;
                    coord_y -= scratch_view->uv_v_extent;
                    scratch_view->vertices[2].vy = scratch_view->vertices[3].vy = coord_y;
                } else {
                    coord_y = part->offset_y;
                    scratch_view->vertices[0].vy = scratch_view->vertices[1].vy = coord_y;
                    coord_y += scratch_view->uv_v_extent;
                    scratch_view->vertices[2].vy = scratch_view->vertices[3].vy = coord_y;
                }

                scratch_view->vertices[0].vx += 6;
                scratch_view->vertices[1].vx += 6;
                RotTransPers4(&scratch_view->vertices[0], &scratch_view->vertices[1],
                              &scratch_view->vertices[2], &scratch_view->vertices[3],
                              &scratch_view->projected_vertices[0].word, &scratch_view->projected_vertices[1].word,
                              &scratch_view->projected_vertices[2].word, &scratch_view->projected_vertices[3].word,
                              &scratch_view->depth_cue, &scratch_view->gte_flag);

                packet->xy0.parts.x = scratch_view->projected_vertices[0].point.x +
                                      scratch_view->screen_origin.point.x;
                packet->xy0.parts.y = scratch_view->projected_vertices[0].point.y +
                                      scratch_view->screen_origin.point.y;
                packet->xy1.parts.x = scratch_view->projected_vertices[1].point.x +
                                      scratch_view->screen_origin.point.x;
                packet->xy1.parts.y = scratch_view->projected_vertices[1].point.y +
                                      scratch_view->screen_origin.point.y;
                packet->xy2.parts.x = scratch_view->projected_vertices[2].point.x +
                                      scratch_view->screen_origin.point.x;
                packet->xy2.parts.y = scratch_view->projected_vertices[2].point.y +
                                      scratch_view->screen_origin.point.y;
                packet->xy3.parts.x = scratch_view->projected_vertices[3].point.x +
                                      scratch_view->screen_origin.point.x;
                projected_y3 = scratch_view->projected_vertices[3].point.y;
                origin_dy = scratch_view->screen_origin.point.y;

                setlen(packet, GPU_POLY_FT4_LENGTH);
                packet->xy3.parts.y = projected_y3 + origin_dy;

                scratch_view->uv_u_extent += scratch_view->uv_u_start;
                scratch_view->uv_v_extent = (scratch_view->uv_v_start + scratch_view->uv_v_extent)
                                            << SPRITE_UV_COMPONENT_BITS;
                scratch_view->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                uv_word = scratch_view->uv_v_start + scratch_view->uv_u_start;

                uv_word += (part->tpage & 0x80) ? SHADOW_CLUT_PACKED_WIDE : SHADOW_CLUT_PACKED;
                packet->tex0.word = uv_word;
                packet->tex1.word = scratch_view->uv_v_start +
                                    scratch_view->uv_u_extent +
                                    ((s16)part->tpage << 16);

                bottom_left_uv = (u16)scratch_view->uv_v_extent;
                u_left = (u16)scratch_view->uv_u_start;
                x0 = packet->xy0.parts.x;
                bottom_left_uv += u_left;
                packet->tex2.halves.uv = bottom_left_uv;

                bottom_right_uv = (u16)scratch_view->uv_v_extent;
                u_right = (u16)scratch_view->uv_u_extent;
                x3 = packet->xy3.parts.x;
                bottom_right_uv += u_right;
                packet->tex3.halves.uv = bottom_right_uv;

                if (x3 < x0) {
                    packet->tex1.bytes.u--;
                    packet->tex3.bytes.u--;
                }
                if (packet->xy0.parts.y > packet->xy3.parts.y) {
                    packet->tex2.bytes.v--;
                    packet->tex3.bytes.v--;
                }

                packet->color.word = sprite->color.word;
                packet->color.c.cd = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
                AddPrim(scratch_view->ordering_table + scratch_view->sort_depth, packet);
                packet++;
                change = (PriorityAndQuad *)packet;
                SetPriority(&change->priority, 1, 0);
                AddPrim(scratch_view->ordering_table + scratch_view->sort_depth, &change->priority);
                packet = &change->quad;
            }

            flags = part->flags;
            if (flags < 0) {
                break;
            }
        }
        PopMatrix();
    }

    game_work->draw_buffer->packetCursor = packet;
}
