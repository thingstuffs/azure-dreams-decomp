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
#include "dungeon/effect/sprite/render_rotated_effect_quads.h"

/* Transform, shade, and enqueue visible textured quads for the model. */
void transform_shade_and_queue_model_quads(MATRIX *parent_matrix, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    SpriteQuadScratch *scratch;
    ShadedModelQuad *face;
    PackedQuadVertex *positions;
    SVECTOR *normals;
    ShadedModelPacket *packet;
    CVECTOR *base_color;
    GpuContext *state;
    GameWork *work = &g_game_work;
    ShadedModel *descriptor;
    u32 xy;
    u32 second;
    u32 third;
    u32 fourth;
    u32 last;
    s32 flags;
    MATRIX saved_transform;


    PushMatrix();

    scratch = SPRITE_SCRATCH;
    scratch->input.vx = sprite->scale_x;
    scratch->input.vy = sprite->scale_y;
    scratch->input.vz = sprite->offset_x;
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;

    ReadRotMatrix(&saved_transform);

    scratch->matrix_50.m[2][2] = 0x1000;
    scratch->matrix_50.m[1][1] = 0x1000;
    scratch->matrix_50.m[0][0] = 0x1000;
    scratch->matrix_50.m[2][1] = 0;
    scratch->matrix_50.m[2][0] = 0;
    scratch->matrix_50.m[1][2] = 0;
    scratch->matrix_50.m[1][0] = 0;
    scratch->matrix_50.m[0][2] = 0;
    scratch->matrix_50.m[0][1] = 0;

    RotMatrixX(sprite->angle_x, &scratch->matrix_50);
    RotMatrixZ(sprite->angle_z, &scratch->matrix_50);
    RotMatrixY(sprite->angle_y, &scratch->matrix_50);

    if (sprite->flags & SPRITE_FLIP_X) {
        scratch->input.vx = -scratch->input.vx;
    }
    if (sprite->flags & SPRITE_FLIP_Y) {
        scratch->input.vy = -scratch->input.vy;
    }

    ScaleMatrix(&scratch->matrix_50, &scratch->input);
    TransMatrix(&scratch->matrix_50, &scratch->translation);
    CompMatrix(&scratch->matrix_50, parent_matrix, &scratch->matrix_D0);
    CompMatrix(&saved_transform, &scratch->matrix_D0, &scratch->matrix_50);
    SetTransMatrix(&scratch->matrix_50);
    SetRotMatrix(&scratch->matrix_50);

    state = work->draw_buffer;
    base_color = (CVECTOR *)&sprite->color;
    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = state->packetCursor;
    sprite->flags |= SPRITE_OFFSCREEN;

    descriptor = sprite->source;
    face = descriptor->quads;
    positions = descriptor->positions;
    normals = descriptor->normals;

    for (;;) {
        /* BYTES: Each vertex word is read before the previous one is stored; copying x and y separately changes the loads. */
        xy = positions[face->vertices[0]].xy;
        second = face->vertices[1];
        ((PackedQuadVertex *)&scratch->vertices[0])->xy = xy;
        xy = positions[second].xy;
        third = face->vertices[2];
        ((PackedQuadVertex *)&scratch->vertices[1])->xy = xy;
        fourth = face->vertices[3];
        ((PackedQuadVertex *)&scratch->vertices[2])->xy = positions[third].xy;
        xy = positions[fourth].xy;
        scratch->vertices[0].vz = positions[face->vertices[0]].z;
        scratch->vertices[1].vz = positions[face->vertices[1]].z;
        scratch->vertices[2].vz = positions[face->vertices[2]].z;
        last = face->vertices[3];
        ((PackedQuadVertex *)&scratch->vertices[3])->xy = xy;
        scratch->vertices[3].vz = positions[last].z;
        scratch->sort_depth = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                              &scratch->vertices[2], &scratch->vertices[3],
                              &packet->xy0, &packet->xy1,
                              &packet->xy2, &packet->xy3,
                              &scratch->depth_cue, &scratch->gte_flag);

        switch (sprite->flags & (SPRITE_FLIP_X | SPRITE_FLIP_Y)) {
        case 0:
            scratch->winding = NormalClip(packet->xy0, packet->xy1, packet->xy2);
            break;
        case 1:
            scratch->winding = NormalClip(packet->xy1, packet->xy0, packet->xy2);
            break;
        case 2:
            scratch->winding = NormalClip(packet->xy2, packet->xy1, packet->xy0);
            break;
        default:
            scratch->winding = NormalClip(packet->xy2, packet->xy0, packet->xy1);
            break;
        }
        if (scratch->winding > 0) {
            scratch->sort_depth -= depth_bias;
            if (scratch->sort_depth < 0x1E0U) {
                NormalColorCol(&normals[face->normals[0]],
                              base_color, &packet->color0);
                NormalColorCol(&normals[face->normals[1]],
                              base_color, &packet->color1);
                NormalColorCol(&normals[face->normals[2]],
                              base_color, &packet->color2);
                NormalColorCol(&normals[face->normals[3]],
                              base_color, &packet->color3);

                /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                *(s32 *)&packet->u0 = face->uv0_clut;
                packet->clut += sprite->clut;
                /* BYTES: The UV pair and palette or texture-page selector are stored together. Separate members split the word store into byte and halfword stores. */
                *(s32 *)&packet->u1 = face->uv1_tpage;
                if (sprite->tpage_abr != 0) {
                    packet->tpage = (packet->tpage & 0xFF9F) + sprite->tpage_abr;
                }
                packet->uv2 = face->uv2;
                packet->uv3 = face->uv3;

                SetPolyGT4(packet);
                flags = sprite->flags;
                if (flags & SPRITE_SET_SEMI_TRANS) {
                    if (flags & SPRITE_SEMI_TRANS) {
                        packet->color0.cd |= 2;
                    }
                }
                AddPrim(scratch->ordering_table + scratch->sort_depth,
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
    work->draw_buffer->packetCursor = packet;
}

/* Updates each linked state from its input values and delta using scratchpad memory. */
s32 queue_linked_visible_rectangle_copies(RectangleCopy *initial_state, ObjectPosition *input_values, SpriteFrameState *sprite) {
    RectangleCopy *state = initial_state;
    ObjectPosition *position = input_values;
    SpriteFrameState *delta = sprite;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;

    for (;;) {
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->sort_depth =
            RotTransPers(&scratch->position, (s32 *)&scratch->screen_origin,
                          &scratch->depth_cue, &scratch->gte_flag) -
            delta->depth_bias;
        queue_visible_rectangle_copy(state, scratch);
        next_node = NODE_HEADER(state)->chain_next;
        if (next_node == NULL)
            break;
        state = NODE_BODY(next_node);
        position = next_node->position;
        delta = next_node->sprite;
    }
    return 0;
}

struct RectangleCopy;

/* Processes linked entries with position values staged in scratchpad memory. */
s32 queue_linked_rectangles_at_position(RectangleCopy *entry_data, struct ObjectPosition *initial_position) {
    ObjectPosition *position = initial_position;
    RectangleCopy *data = entry_data;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    ObjectNodeHeader *next_node;
    s32 offset;

    for (;;) {
        offset = data->width >> 1;
        scratch->screen_origin.x = position->x.w.i - offset;
        scratch->screen_origin.y = position->y.w.i;
        scratch->sort_depth = position->z.w.i;
        queue_visible_rectangle_copy(data, scratch);
        next_node = NODE_HEADER(data)->chain_next;
        if (next_node == 0) {
            break;
        }
        data = NODE_BODY(next_node);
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
    if (scratch->sort_depth < 480U) {
        source_x = scratch->screen_origin.x;
        source_y = scratch->screen_origin.y;
        dest_x = source_x + copy_rect->delta_x;
        dest_y = source_y + copy_rect->delta_y;
        if (dest_x >= 0) {
            width = copy_rect->width;
            if (((dest_x + width) < 320) && (dest_y >= 0)) {
                height = copy_rect->height;
                if (((dest_y + height) < 224) && (source_x >= 0) && ((source_x + width) < 320) && (source_y >= 0)
                    && ((source_y + height) < 224)) {
                    source_rect.x = scratch->screen_origin.x;
                    buffer_y = (s16)scratch->screen_origin.y;
                    if ((s16)second_buffer) {
                        buffer_y += 224;
                    }
                    source_rect.y = buffer_y;
                    source_rect.w = copy_rect->width;
                    source_rect.h = copy_rect->height;
                    SetDrawMove(cursor, &source_rect, source_x + copy_rect->delta_x, (s16)buffer_y + copy_rect->delta_y);
                    packet = cursor;
                    cursor++;
                    AddPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + scratch->sort_depth], packet);
                }
            }
        }
    }
    work->draw_buffer->packetCursor = cursor;
}
