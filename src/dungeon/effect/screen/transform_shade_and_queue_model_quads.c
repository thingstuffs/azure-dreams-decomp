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

/* Scratchpad slots transform_shade_and_queue_model_quads works in. */
typedef struct ModelQuadScratch {
    /* 0x000 */ u8 pad_000[0x20];
    /* 0x020 */ u32 *ordering_table;
    /* 0x024 */ u8 pad_024[0xC];
    /* 0x030 */ VECTOR scale; /* ScaleMatrix scale; negative on a flipped axis */
    /* 0x040 */ VECTOR translation;
    /* 0x050 */ MATRIX model_matrix; /* rotation, scale and place of the model; at the end the matrix set into the GTE */
    /* 0x070 */ RotatedCorner vertices[4]; /* RotAverage4 inputs */
    /* 0x090 */ s32 depth_cue;
    /* 0x094 */ s32 gte_flag;
    /* 0x098 */ u8 pad_098[0x28];
    /* 0x0C0 */ s32 sort_depth; /* RotAverage4 result; depth in the ordering table */
    /* 0x0C4 */ u8 pad_0C4[0xC];
    /* 0x0D0 */ MATRIX parent_model_matrix; /* CompMatrix of model_matrix and the caller's matrix */
    /* 0x0F0 */ u8 pad_0F0[0x24];
    /* 0x114 */ s32 winding; /* NormalClip result of the projected quad */
} ModelQuadScratch;

/* Transform, shade, and enqueue visible textured quads for the model. */
void transform_shade_and_queue_model_quads(MATRIX *piece_matrix, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    ModelQuadScratch *scratch;
    ShadedModelQuad *face;
    PackedQuadVertex *positions;
    SVECTOR *normals;
    ShadedModelPacket *packet;
    CVECTOR *base_color;
    GpuContext *draw_buffer;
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

    scratch = (ModelQuadScratch *)0x1F800000;
    scratch->scale.vx = sprite->scale_x;
    scratch->scale.vy = sprite->scale_y;
    scratch->scale.vz = sprite->offset_x;
    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;

    ReadRotMatrix(&saved_transform);

    scratch->model_matrix.m[2][2] = ONE;
    scratch->model_matrix.m[1][1] = ONE;
    scratch->model_matrix.m[0][0] = ONE;
    scratch->model_matrix.m[2][1] = 0;
    scratch->model_matrix.m[2][0] = 0;
    scratch->model_matrix.m[1][2] = 0;
    scratch->model_matrix.m[1][0] = 0;
    scratch->model_matrix.m[0][2] = 0;
    scratch->model_matrix.m[0][1] = 0;

    RotMatrixX(sprite->angle_x, &scratch->model_matrix);
    RotMatrixZ(sprite->angle_z, &scratch->model_matrix);
    RotMatrixY(sprite->angle_y, &scratch->model_matrix);

    if (sprite->flags & SPRITE_FLIP_X) {
        scratch->scale.vx = -scratch->scale.vx;
    }
    if (sprite->flags & SPRITE_FLIP_Y) {
        scratch->scale.vy = -scratch->scale.vy;
    }

    ScaleMatrix(&scratch->model_matrix, &scratch->scale);
    TransMatrix(&scratch->model_matrix, &scratch->translation);
    CompMatrix(&scratch->model_matrix, piece_matrix, &scratch->parent_model_matrix);
    CompMatrix(&saved_transform, &scratch->parent_model_matrix, &scratch->model_matrix);
    SetTransMatrix(&scratch->model_matrix);
    SetRotMatrix(&scratch->model_matrix);

    draw_buffer = work->draw_buffer;
    base_color = (CVECTOR *)&sprite->color;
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
        second = face->vertices[1];
        scratch->vertices[0].packed.xy = xy;
        xy = positions[second].xy;
        third = face->vertices[2];
        scratch->vertices[1].packed.xy = xy;
        fourth = face->vertices[3];
        scratch->vertices[2].packed.xy = positions[third].xy;
        xy = positions[fourth].xy;
        scratch->vertices[0].packed.z = positions[face->vertices[0]].z;
        scratch->vertices[1].packed.z = positions[face->vertices[1]].z;
        scratch->vertices[2].packed.z = positions[face->vertices[2]].z;
        last = face->vertices[3];
        scratch->vertices[3].packed.xy = xy;
        scratch->vertices[3].packed.z = positions[last].z;
        scratch->sort_depth = RotAverage4(&scratch->vertices[0].vector, &scratch->vertices[1].vector,
                              &scratch->vertices[2].vector, &scratch->vertices[3].vector,
                              &packet->xy0, &packet->xy1,
                              &packet->xy2, &packet->xy3,
                              &scratch->depth_cue, &scratch->gte_flag);

        switch (sprite->flags & (SPRITE_FLIP_X | SPRITE_FLIP_Y)) {
        case 0:
            scratch->winding = NormalClip(packet->xy0, packet->xy1, packet->xy2);
            break;
        case SPRITE_FLIP_X:
            scratch->winding = NormalClip(packet->xy1, packet->xy0, packet->xy2);
            break;
        case SPRITE_FLIP_Y:
            scratch->winding = NormalClip(packet->xy2, packet->xy1, packet->xy0);
            break;
        default:
            scratch->winding = NormalClip(packet->xy2, packet->xy0, packet->xy1);
            break;
        }
        if (scratch->winding > 0) {
            scratch->sort_depth -= depth_bias;
            if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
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
                    packet->tpage = (packet->tpage & (0xFFFF & ~BLEND_MASK)) + sprite->tpage_abr;
                }
                packet->uv2 = face->uv2;
                packet->uv3 = face->uv3;

                SetPolyGT4(packet);
                flags = sprite->flags;
                if (flags & SPRITE_SET_SEMI_TRANS) {
                    if (flags & SPRITE_SEMI_TRANS) {
                        packet->color0.cd |= GPU_CODE_SEMI_TRANS;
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

/* Queues a visible rectangle copy for each node of the linked chain at its projected position less the depth bias,
 * and returns 0. */
s32 queue_linked_visible_rectangle_copies(RectangleCopy *first_copy, ObjectPosition *first_position, SpriteFrameState *sprite) {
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
        if (next_node == 0) {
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
                if (((dest_y + height) < 224) && (source_x >= 0) && ((source_x + width) < 320) && (source_y >= 0)
                    && ((source_y + height) < 224)) {
                    source_rect.x = scratch->screen_origin.point.x;
                    buffer_y = (s16)scratch->screen_origin.point.y;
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
