/* Project and shade model faces and queue visible rectangle copies. */
/* Project and shade model faces and queue visible rectangle copies. */
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/spell/lasleep/clipped_sprite_wave_rendering.h"
#include "town/player/overlay_height_data.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "engine/graphics/lit_mesh.h"

/* Transform, shade, and enqueue visible textured quads for the model. */
void transform_shade_and_queue_model_quads(MATRIX *piece_matrix, ObjectPosition *position, SpriteFrameState *sprite,
                                           s16 depth_bias) {
    LitMeshDrawScratch *scratch;
    ShadedModelQuad *face;
    PackedQuadVertex *positions;
    SVECTOR *normals;
    ShadedTexturedQuad *packet;
    CVECTOR *base_color;
    GpuContext *draw_buffer;
    GameWork *game_work = &g_game_work;
    ShadedModel *descriptor;
    u32 xy;
    u32 index1;
    u32 index2;
    u32 xy_index3;
    u32 z_index3;
    s32 sprite_flags;
    MATRIX saved_transform;

    PushMatrix();

    scratch = (LitMeshDrawScratch *)0x1F800000;
    scratch->scale.vx = sprite->scale_x;
    scratch->scale.vy = sprite->scale_y;
    scratch->scale.vz = sprite->offset_x;
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;

    ReadRotMatrix(&saved_transform);

    scratch->transform.m[2][2] = ONE;
    scratch->transform.m[1][1] = ONE;
    scratch->transform.m[0][0] = ONE;
    scratch->transform.m[2][1] = 0;
    scratch->transform.m[2][0] = 0;
    scratch->transform.m[1][2] = 0;
    scratch->transform.m[1][0] = 0;
    scratch->transform.m[0][2] = 0;
    scratch->transform.m[0][1] = 0;

    RotMatrixX(sprite->angle_x, &scratch->transform);
    RotMatrixZ(sprite->angle_z, &scratch->transform);
    RotMatrixY(sprite->angle_y, &scratch->transform);

    if (sprite->flags & SPRITE_FLIP_X) {
        scratch->scale.vx = -scratch->scale.vx;
    }
    if (sprite->flags & SPRITE_FLIP_Y) {
        scratch->scale.vy = -scratch->scale.vy;
    }

    ScaleMatrix(&scratch->transform, &scratch->scale);
    TransMatrix(&scratch->transform, &scratch->translation);
    CompMatrix(&scratch->transform, piece_matrix, &scratch->composed_transform);
    CompMatrix(&saved_transform, &scratch->composed_transform, &scratch->transform);
    SetTransMatrix(&scratch->transform);
    SetRotMatrix(&scratch->transform);

    draw_buffer = game_work->draw_buffer;
    base_color = &sprite->color.c;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = draw_buffer->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;

    descriptor = sprite->source;
    face = descriptor->quads;
    positions = descriptor->positions;
    normals = descriptor->normals;

    for (;;) {
        /* BYTES: Each next vertex index is read before the previous x and y word is stored; copying x and y separately changes the loads. */
        xy = positions[face->vertices[0]].xy;
        index1 = face->vertices[1];
        scratch->vertices[0].packed.xy = xy;
        xy = positions[index1].xy;
        index2 = face->vertices[2];
        scratch->vertices[1].packed.xy = xy;
        xy_index3 = face->vertices[3];
        scratch->vertices[2].packed.xy = positions[index2].xy;
        xy = positions[xy_index3].xy;
        scratch->vertices[0].packed.z = positions[face->vertices[0]].z;
        scratch->vertices[1].packed.z = positions[face->vertices[1]].z;
        scratch->vertices[2].packed.z = positions[face->vertices[2]].z;
        z_index3 = face->vertices[3];
        scratch->vertices[3].packed.xy = xy;
        scratch->vertices[3].packed.z = positions[z_index3].z;
        scratch->depth = RotAverage4(&scratch->vertices[0].vector, &scratch->vertices[1].vector,
                                     &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                                     &packet->xy0.word, &packet->xy1.word,
                                     &packet->xy2.word, &packet->xy3.word,
                                     &scratch->depth_cue, &scratch->gte_flag);

        switch (sprite->flags & (SPRITE_FLIP_X | SPRITE_FLIP_Y)) {
        case 0:
            scratch->clip = NormalClip(packet->xy0.word, packet->xy1.word, packet->xy2.word);
            break;
        case SPRITE_FLIP_X:
            scratch->clip = NormalClip(packet->xy1.word, packet->xy0.word, packet->xy2.word);
            break;
        case SPRITE_FLIP_Y:
            scratch->clip = NormalClip(packet->xy2.word, packet->xy1.word, packet->xy0.word);
            break;
        default:
            scratch->clip = NormalClip(packet->xy2.word, packet->xy0.word, packet->xy1.word);
            break;
        }
        if (scratch->clip > 0) {
            scratch->depth -= depth_bias;
            if (scratch->depth < GPU_ORDER_DEPTH_LIMIT) {
                NormalColorCol(&normals[face->normals[0]],
                               base_color, &packet->color0.c);
                NormalColorCol(&normals[face->normals[1]],
                               base_color, &packet->color1.c);
                NormalColorCol(&normals[face->normals[2]],
                               base_color, &packet->color2.c);
                NormalColorCol(&normals[face->normals[3]],
                               base_color, &packet->color3.c);

                /* Keep the UV pair and selector in one word store. */
                packet->uv0.word = face->uv0_clut;
                packet->uv0.halves.attr += sprite->clut;
                /* Keep the UV pair and selector in one word store. */
                packet->uv1.word = face->uv1_tpage;
                if (sprite->tpage_abr != 0) {
                    packet->uv1.halves.attr = (packet->uv1.halves.attr & ~BLEND_MASK) + sprite->tpage_abr;
                }
                packet->uv2.halves.uv = face->uv2;
                packet->uv3.halves.uv = face->uv3;

                SetPolyGT4(packet);
                sprite_flags = sprite->flags;
                if (sprite_flags & SPRITE_SET_SEMI_TRANS) {
                    if (sprite_flags & SPRITE_SEMI_TRANS) {
                        packet->color0.c.cd |= GPU_CODE_SEMI_TRANS;
                    }
                }
                AddPrim(scratch->ordering_table + scratch->depth,
                        packet);
                packet++;
                sprite->flags &= ~SPRITE_OFFSCREEN;
            }
        }

        if (face->type == 1 && face->end < 0) {
            break;
        }
        face++;
    }

    PopMatrix();
    game_work->draw_buffer->packetCursor = packet;
}

/* Projects each node, subtracts the sprite bias from its sort depth, queues each visible rectangle copy,
 * and returns 0. */
s32 queue_linked_visible_rectangle_copies(RectangleCopy *first_copy, ObjectPosition *first_position,
                                          SpriteFrameState *sprite) {
    RectangleCopy *copy = first_copy;
    ObjectPosition *position = first_position;
    SpriteFrameState *current_sprite = sprite;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->sort_depth =
            RotTransPers(&scratch->position, &scratch->screen_origin.word,
                         &scratch->depth_cue, &scratch->gte_flag) -
            current_sprite->depth_bias;
        queue_visible_rectangle_copy(copy, scratch);
        next_node = NODE_HEADER(copy)->chain_next;
        if (next_node == NULL)
            break;
        copy = NODE_BODY(next_node);
        position = next_node->position;
        current_sprite = next_node->sprite;
    }
    return 0;
}

struct RectangleCopy;

/* Processes linked entries with position values staged in scratchpad memory. */
s32 queue_linked_rectangles_at_position(RectangleCopy *first_copy, struct ObjectPosition *initial_position) {
    ObjectPosition *position = initial_position;
    RectangleCopy *copy = first_copy;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;
    s32 offset;

    for (;;) {
        offset = copy->width >> 1;
        scratch->screen_origin.point.x = position->x.w.i - offset;
        scratch->screen_origin.point.y = position->y.w.i;
        scratch->sort_depth = position->z.w.i;
        queue_visible_rectangle_copy(copy, scratch);
        next_node = NODE_HEADER(copy)->chain_next;
        if (next_node == NULL) {
            break;
        }
        copy = NODE_BODY(next_node);
        position = next_node->position;
    }
    return 0;
}

/* Queue a rectangle copy when both source and destination fit on screen. */
void queue_visible_rectangle_copy(RectangleCopy *copy_rect, SpriteQuadScratch *scratch) {
    RECT source_rect;
    s16 source_y, width, source_x, height;
    s32 dest_y, second_buffer, dest_x, buffer_y;
    DR_MOVE *packet;
    DR_MOVE *cursor;
    GameWork *work = &g_game_work;

    cursor = work->draw_buffer->packetCursor;
    second_buffer = work->draw_buffer != upper_draw_context;
    if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
        source_x = scratch->screen_origin.point.x;
        source_y = scratch->screen_origin.point.y;
        dest_x = source_x + copy_rect->delta_x;
        dest_y = source_y + copy_rect->delta_y;
        if (dest_x >= 0) {
            width = copy_rect->width;
            if (((dest_x + width) < 320) && (dest_y >= 0)) {
                height = copy_rect->height;
                if (((dest_y + height) < OVERLAY_BUFFER_HEIGHT) && (source_x >= 0) && ((source_x + width) < 320) &&
                    (source_y >= 0) &&
                    ((source_y + height) < OVERLAY_BUFFER_HEIGHT)) {
                    source_rect.x = scratch->screen_origin.point.x;
                    buffer_y = (s16)scratch->screen_origin.point.y;
                    if ((s16)second_buffer) {
                        buffer_y += OVERLAY_BUFFER_HEIGHT;
                    }
                    source_rect.y = buffer_y;
                    source_rect.w = copy_rect->width;
                    source_rect.h = copy_rect->height;
                    SetDrawMove(cursor, &source_rect, source_x + copy_rect->delta_x,
                                (s16)buffer_y + copy_rect->delta_y);
                    packet = cursor;
                    cursor++;
                    AddPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + scratch->sort_depth], packet);
                }
            }
        }
    }
    work->draw_buffer->packetCursor = cursor;
}
