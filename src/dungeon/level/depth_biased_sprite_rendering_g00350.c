#include "shared/sprite_frame_state.h"
/* Depth biased sprite rendering. */
#include "dungeon/level/depth_biased_sprite_rendering_g00350.h"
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
    GameWork *state = &g_game_work;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *previous;

    scratch->angles.vx = -state->view.camera_rotation.parts.camera_rotation_x;
    scratch->angles.vy = -state->view.camera_rotation.parts.camera_rotation_y;
    scratch->angles.vz = state->view.view_rotation_offset.vz;

    for (;;) {
        ObjectNodeHeader *object = body->owner;
        SpriteFrameState *primitive = object->sprite;

        if (!(primitive->flags & SPRITE_OFFSCREEN)) {
            ObjectPosition *coord = object->position;
            u16 world_x = coord->x.w.i;
            u16 world_y = coord->y.w.i;
            s16 depth = sample_terrain_surface_height(world_x, world_y, coord->z.w.i);
            draw_sprite_shadow(coord, primitive, depth, 0);
            if (is_frame_packet_arena_overflowed(state->draw_buffer->packetCursor) != 0) {
                break;
            }
        }
        previous = NODE_HEADER(body)->chain_next;
        if (previous == 0) {
            break;
        }
        body = NODE_BODY(previous);
    }
    return 0;
}

/* Project sprite tiles and append textured quads to the ordering table. */
void draw_sprite_shadow(ObjectPosition *position, SpriteFrameState *sprite, s16 world_z, s32 depth_bias)
{
    SpriteQuadScratch *scratch_view = SPRITE_SCRATCH;
    GpuContext **root_ptr;
    MATRIX *matrix;
    POLY_FT4 *packet;
    PriorityAndQuad *change;
    SpritePartCommand *part;
    GpuContext *root;
    u32 projected_depth;
    u32 biased_depth;
    u32 ot_index;
    s32 scale;
    s32 clamped_scale;
    s32 uv_word;
    s16 coord_x;
    s16 coord_y;
    s16 sprite_z;

    root = g_game_work.draw_buffer;
    packet = root->packetCursor;
    scratch_view->ordering_table = &root->orderTag[GPU_ORDER_DEPTH_BASE];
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
    root_ptr = &g_game_work.draw_buffer;
    scratch_view->position.vy = position->y.w.i;
    scratch_view->position.vz = world_z;

    projected_depth = RotTransPers(&scratch_view->position, &scratch_view->screen_origin.word,
                              &scratch_view->depth_cue, &scratch_view->gte_flag);
    matrix = &sprite_projection_matrix;
    scratch_view->sort_depth = projected_depth;
    matrix->t[2] = projected_depth * 4;
    biased_depth = projected_depth - 7;
    ot_index = biased_depth - depth_bias;
    scratch_view->sort_depth = ot_index;

    if (ot_index < GPU_ORDER_DEPTH_LIMIT) {
        PushMatrix();

        sprite_z = scratch_view->position.vz;
        scratch_view->screen_origin.point.x -= 0xA0;
        scratch_view->screen_origin.point.y -= 0x78;
        scale = ((position->z.w.i - sprite_z) << 5) + 0x1000;
        scratch_view->input.vz = scale;
        if (scale < 0) {
            scratch_view->input.vz = 0;
        }

        clamped_scale = scratch_view->input.vz;
        scratch_view->input.vx = clamped_scale;
        scratch_view->input.vy = clamped_scale / 2;
        RotMatrix(&scratch_view->angles, &scratch_view->matrix_D0);

        CompMatrix(matrix, &scratch_view->matrix_D0, &scratch_view->matrix_50);
        ScaleMatrix(&scratch_view->matrix_50, &scratch_view->input);

        scratch_view->input.vx = sprite->scale_x;
        scratch_view->input.vy = sprite->scale_y;
        scratch_view->input.vz = 0x1000;
        ScaleMatrix(&scratch_view->matrix_50, &scratch_view->input);
        SetTransMatrix(&scratch_view->matrix_50);
        SetRotMatrix(&scratch_view->matrix_50);

        for (;;) {
            if (!(part->flags & SPRITE_PART_CALLBACK)) {
                u16 bottom_y;
                u16 screen_y;
                s32 bottom_right_uv;
                s32 u_right;
                s32 right_x;
                s32 bottom_left_uv;
                s32 u_left;
                s32 left_x;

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

                packet->x0 = scratch_view->projected_vertices[0].point.x
                    + scratch_view->screen_origin.point.x;
                packet->y0 = scratch_view->projected_vertices[0].point.y
                    + scratch_view->screen_origin.point.y;
                packet->x1 = scratch_view->projected_vertices[1].point.x
                    + scratch_view->screen_origin.point.x;
                packet->y1 = scratch_view->projected_vertices[1].point.y
                    + scratch_view->screen_origin.point.y;
                packet->x2 = scratch_view->projected_vertices[2].point.x
                    + scratch_view->screen_origin.point.x;
                packet->y2 = scratch_view->projected_vertices[2].point.y
                    + scratch_view->screen_origin.point.y;
                packet->x3 = scratch_view->projected_vertices[3].point.x
                    + scratch_view->screen_origin.point.x;
                bottom_y = scratch_view->projected_vertices[3].point.y;
                screen_y = scratch_view->screen_origin.point.y;

                setlen(packet, GPU_POLY_FT4_LENGTH);
                packet->y3 = bottom_y + screen_y;

                scratch_view->uv_u_extent += scratch_view->uv_u_start;
                scratch_view->uv_v_extent = (scratch_view->uv_v_start
                    + scratch_view->uv_v_extent) << 8;
                scratch_view->uv_v_start <<= 8;
                uv_word = scratch_view->uv_v_start + scratch_view->uv_u_start;

                {
                    u32 texture_page;

                    if (part->tpage & 0x80) {

                        texture_page = 0x7F800000;
                        uv_word += texture_page;
                    } else {
                        texture_page = 0x7FC00000;
                        uv_word += texture_page;
                    }

                }
                /* BYTES: The first UV pair and palette selector are stored together. Separate members generate two byte stores and one halfword store. */
                *(s32 *)&packet->u0 = uv_word;
                /* BYTES: The second UV pair and texture-page selector are stored together. Separate members generate two byte stores and one halfword store. */
                *(s32 *)&packet->u1 = scratch_view->uv_v_start +
                                                      scratch_view->uv_u_extent +
                                                      ((s16)part->tpage << 16);

                bottom_left_uv = (u16)scratch_view->uv_v_extent;
                u_left = (u16)scratch_view->uv_u_start;
                left_x = packet->x0;
                bottom_left_uv += u_left;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(s16 *)&packet->u2 = bottom_left_uv;

                bottom_right_uv = (u16)scratch_view->uv_v_extent;
                u_right = (u16)scratch_view->uv_u_extent;
                right_x = packet->x3;
                bottom_right_uv += u_right;
                /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                *(s16 *)&packet->u3 = bottom_right_uv;

                if (right_x < left_x) {
                    packet->u1--;
                    packet->u3--;
                }
                if (packet->y0 > packet->y3) {
                    packet->v2--;
                    packet->v3--;
                }

                /* BYTES: Sprite RGB and command are copied with one word load and store. Separate members copy four individual bytes. */
                *(s32 *)&packet->r0 = sprite->color.word;
                packet->code = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
                AddPrim(scratch_view->ordering_table + scratch_view->sort_depth, packet);
                packet++;
                change = (PriorityAndQuad *)packet;
                SetPriority(&change->priority, 1, 0);
                AddPrim(scratch_view->ordering_table + scratch_view->sort_depth, &change->priority);
                packet = &change->quad;
            }

            if ((s8)part->flags >= 0) {

                part++;
                continue;
            }
            break;
        }
        PopMatrix();
    }

    (*root_ptr)->packetCursor = packet;
}
