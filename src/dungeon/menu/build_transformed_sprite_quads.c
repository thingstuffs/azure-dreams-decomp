#include "dungeon/effect/sprite/render_rotated_effect_quads.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/vector.h"
#include "shared/sprite_part_command.h"
#include "dungeon/menu.h"
#include "shared/game_work.h"
#include "slus.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"


/* Packets that follow the first sprite quad: its second copy, the shade over it, and the draw mode and clip area. */
typedef struct ViewportCopyPackets {
    POLY_FT4 sprite;
    POLY_F4 shade;
    DR_MODE mode;
    DR_AREA clip;
} ViewportCopyPackets;

/* The clip area of the whole view and the first sprite quad behind it. */
typedef struct ViewportStartPackets {
    DR_AREA clip;
    POLY_FT4 sprite;
} ViewportStartPackets;

/* Build and enqueue transformed sprite quads and restore the drawing area. */
s32 build_transformed_sprite_quads(InactiveTypeTwelveObjectBody *draw_area, ObjectPosition *position, SpriteFrameState *sprite)
{
    GameWork *state_ptr = &g_game_work;
    GpuContext *state = state_ptr->draw_buffer;
    ViewportSpriteQuadScratch *scratch = VIEWPORT_SPRITE_QUAD_SCRATCH;
    POLY_FT4 *packet = state->packetCursor;
    ViewportStartPackets *start = state->packetCursor;
    POLY_FT4 *packet_view;
    SpritePartCommand *frame;
    POLY_FT4 *copy;
    void *prim;
    ViewportCopyPackets *packets;
    POLY_F4 *quad;
    POLY_FT4 *quad_source;
    POLY_FT4 *copied_quad;
    s16 lower_buffer = state != upper_draw_context;
    s16 vertex_y;
    s16 vertex_x;
    RECT rect;

    scratch->ordering_table = &state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->scale.vz = 0x1000;
    scratch->unk_48 = 0;

    SetDrawArea(packet, &state->draw.clip);
    AddPrim(scratch->ordering_table + position->z.w.i,
                  packet);

    scratch->scale.vx = sprite->scale_x;
    scratch->scale.vy = sprite->scale_y;
    scratch->origin_x = position->x.w.i;
    scratch->origin_y = position->y.w.i;
    frame = sprite->source;
    scratch->sprite_flags = sprite->flags;
    PushMatrix();

    scratch->rotation.vx = 0;
    scratch->rotation.vy = 0;
    scratch->rotation.vz = g_game_work.view.camera_rotation.parts.viewAngle;
    RotMatrix(&scratch->rotation, &scratch->transform);
    ScaleMatrix(&scratch->transform, &scratch->scale);

    scratch->transform.t[2] = 0;
    scratch->transform.t[0] = scratch->origin_x;
    scratch->transform.t[1] = scratch->origin_y;
    SetRotMatrix(&scratch->transform);
    SetTransMatrix(&scratch->transform);

    scratch->center_offset.vx = 0x20 - sprite->offset_x;
    scratch->center_offset.vy = 0x20 - sprite->offset_y;
    scratch->center_offset.vz = 0;
    RotTransSV(&scratch->center_offset, &scratch->center, &scratch->gte_flags);

    packet = &start->sprite;
    packet_view = packet;
    scratch->center.vx -= scratch->origin_x;
    scratch->center.vy -= scratch->origin_y;

    scratch->tex_u = frame->data.texture.u0;
    scratch->tex_v = frame->data.texture.v0;
    scratch->tex_width = frame->data.texture.width;
    scratch->tex_height = frame->data.texture.height;

    vertex_x = frame->offset_x;
    scratch->corners[0].vx = scratch->corners[2].vx = vertex_x;
    vertex_x += scratch->tex_width;
    scratch->corners[1].vx = scratch->corners[3].vx = vertex_x;

    vertex_y = frame->offset_y;
    scratch->corners[0].vz = scratch->corners[1].vz = scratch->corners[2].vz =
        scratch->corners[3].vz = 0;
    scratch->corners[0].vy = scratch->corners[1].vy = vertex_y;
    vertex_y += scratch->tex_height;
    scratch->corners[2].vy = scratch->corners[3].vy = vertex_y;

    /* The projected Z values occupy the UV slots until the texture coordinates are filled. */
    RotTransSV(&scratch->corners[0], (SVECTOR *)&packet_view->x0, &scratch->gte_flags);
    RotTransSV(&scratch->corners[1], (SVECTOR *)&packet_view->x1, &scratch->gte_flags);
    RotTransSV(&scratch->corners[2], (SVECTOR *)&packet_view->x2, &scratch->gte_flags);
    RotTransSV(&scratch->corners[3], (SVECTOR *)&packet_view->x3, &scratch->gte_flags);

    packet_view->x0 += scratch->center.vx;
    packet_view->x1 += scratch->center.vx;
    packet_view->x2 += scratch->center.vx;
    packet_view->x3 += scratch->center.vx;
    packet_view->y0 += scratch->center.vy;
    packet_view->y1 += scratch->center.vy;
    packet_view->y2 += scratch->center.vy;
    packet_view->y3 += scratch->center.vy;

    scratch->tex_width += scratch->tex_u;
    scratch->tex_height =
        (scratch->tex_height + scratch->tex_v) << 8;
    scratch->tex_v <<= 8;

    packet_view->clut = sprite->clut
        + frame->clut;
    /* BYTES: Write the prepared UV pairs as packed values. */
    (*(u16 *)&packet_view->u0) = scratch->tex_v + scratch->tex_u;
    /* BYTES: Writing the texture page separately changes the UV transfer. */
    (*(s32 *)&packet_view->u1) = scratch->tex_v +
        scratch->tex_width +
        ((sprite->tpage_abr | (s16)frame->tpage) << 16);
    /* BYTES: Separate U and V stores change the texture setup. */
    (*(u16 *)&packet_view->u2) = scratch->tex_height + scratch->tex_u;
    /* BYTES: Separate U and V stores change the texture setup. */
    (*(u16 *)&packet_view->u3) = scratch->tex_height + scratch->tex_width;
    /* BYTES: Copy the color word before SetPolyFT4 sets the command. */
    (*(s32 *)&packet_view->r0) = sprite->color.word;
    SetPolyFT4(packet);

    copy = packet + 1;
    copy_words_forward(copy, packet, 0xA);
    packet_view->code |= GPU_CODE_SEMI_TRANS;
    packet = copy;
    packets = prim = packet;
    prim = &packets->shade;
    copied_quad = packet;
    copied_quad->v0 = (copied_quad->v1 += 0x40);
    copied_quad->v2 = (copied_quad->v3 += 0x40);
    copied_quad->tpage |= 0x100;

    AddPrim(scratch->ordering_table + position->z.w.i,
                  packet);
    AddPrim(scratch->ordering_table + position->z.w.i,
                  packet - 1);

    quad = &packets->shade;
    quad_source = copied_quad + 1;
    /* BYTES: Keep the fill and the four packed corner copies in their original order. */
    *(u32 *)&quad->red = 0x00606060;
    /* BYTES: Separate X and Y copies change the corner transfer. */
    *(u32 *)&quad->x0 = *(u32 *)&quad_source[-1].x0;
    /* BYTES: Separate X and Y copies change the corner transfer. */
    *(u32 *)&quad->x1 = *(u32 *)&quad_source[-1].x1;
    /* BYTES: Separate X and Y copies change the corner transfer. */
    *(u32 *)&quad->x2 = *(u32 *)&quad_source[-1].x2;
    /* BYTES: Separate X and Y copies change the corner transfer. */
    *(u32 *)&quad->x3 = *(u32 *)&quad_source[-1].x3;
    quad->red >>= 1;
    quad->green >>= 1;
    quad->blue >>= 1;
    SetPolyF4(prim);
    quad->code |= GPU_CODE_SEMI_TRANS;

    AddPrim(scratch->ordering_table + position->z.w.i,
                  prim);
    prim = &packets->mode;
    SetDrawMode(prim, 0, 0, 0x40, 0);
    AddPrim(scratch->ordering_table + position->z.w.i,
                  prim);

    rect.x = draw_area->view_x;
    rect.y = draw_area->view_y;
    rect.w = draw_area->view_width;
    rect.h = draw_area->view_height;
    prim = &packets->clip;
    if (lower_buffer) {
        rect.y += 0xE0;
    }

    SetDrawArea(prim, &rect);
    AddPrim(scratch->ordering_table + position->z.w.i,
                  prim);
    prim = packets + 1;
    PopMatrix();
    state_ptr->draw_buffer->packetCursor = prim;
    return 0;
}
