#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "shared/gpu_packets.h"
#include "shared/vector.h"
#include "engine/window.h"

#include "sdk/libgpu_types.h"

#define ON_SCREEN(v) \
(((u16)((v).xy.parts.x + 0x20) < 0x181U) && \
    ((u16)((v).xy.parts.y + 0x20) < 0x121U))

/* Project and enqueue visible textured and translucent blue gradient rectangles. */
void draw_window_rects(DRAW_DESC *desc) {
    SVECTOR vertices[4];
    struct {
        PackedScreenPoint xy;
        u32 pad; /* Keep the eight-byte spacing of the RotTransPers4 outputs. */
    } projected[4];
    s32 depth_cue;
    s32 transform_flags;
    TEX_RECT *textured;
    TEX_RECT *gradient;
    WindowModel *model;
    POLY_FT4 *tex_quad;
    POLY_G4 *gradient_quad;
    DR_MODE *draw_mode;
    GpuContext *display;
    GpuContext **displays;
    s32 page_u;
    s32 tex_u;
    s32 page_y;
    s32 tex_v;

    model = desc->render.model;
    textured = &desc->textured;
    gradient = &desc->gradient;
    displays = &g_game_work.draw_buffer;

    vertices[0].vx = vertices[2].vx = textured->origin.x;
    vertices[1].vx = vertices[3].vx = textured->origin.x + textured->size.width;
    vertices[0].vy = vertices[1].vy = textured->origin.y;
    vertices[2].vy = vertices[3].vy = textured->origin.y + textured->size.height;
    vertices[0].vz = vertices[1].vz = vertices[2].vz = vertices[3].vz = 0;

    RotTransPers4(&vertices[0], &vertices[1], &vertices[2], &vertices[3],
                  &projected[0].xy.word, &projected[1].xy.word, &projected[2].xy.word, &projected[3].xy.word,
                  &depth_cue, &transform_flags);

    if (ON_SCREEN(projected[0]) | ON_SCREEN(projected[1]) |
        ON_SCREEN(projected[2]) | ON_SCREEN(projected[3])) {
        display = g_game_work.draw_buffer;
        tex_quad = display->packetCursor;
        display->packetCursor = tex_quad + 1;
        SetPolyFT4(tex_quad);

        tex_quad->clut = GetClut(textured->clut_x, textured->clut_y);
        tex_quad->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, textured->page.x, textured->page.y);
        tex_quad->color.c.r = tex_quad->color.c.g = tex_quad->color.c.b = textured->color;

        page_u = (textured->page.x % 64) * 4;
        tex_u = (u8)textured->tex_x + page_u;
        tex_quad->u0 = tex_quad->u2 = tex_u;
        tex_u += (u8)textured->texture_size.width;
        tex_quad->u1 = tex_quad->u3 = tex_u;

        page_y = textured->page.y;
        tex_v = (page_y %= 256) + (u8)textured->tex_y;
        tex_quad->v0 = tex_quad->v1 = tex_v;
        tex_v += (u8)textured->texture_size.height;
        tex_quad->v2 = tex_quad->v3 = tex_v;

        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&tex_quad->x0 = projected[0].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&tex_quad->x1 = projected[1].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&tex_quad->x2 = projected[2].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&tex_quad->x3 = projected[3].xy.word;
        AddPrim(&g_game_work.draw_buffer->orderTag[model->ordering_depth], tex_quad);
    }

    vertices[0].vx = vertices[2].vx = gradient->origin.x;
    vertices[1].vx = vertices[3].vx = gradient->origin.x + gradient->size.width;
    vertices[0].vy = vertices[1].vy = gradient->origin.y;
    vertices[2].vy = vertices[3].vy = gradient->origin.y + gradient->size.height;
    vertices[0].vz = vertices[1].vz = vertices[2].vz = vertices[3].vz = 0;

    RotTransPers4(&vertices[0], &vertices[1], &vertices[2], &vertices[3],
                  &projected[0].xy.word, &projected[1].xy.word, &projected[2].xy.word, &projected[3].xy.word,
                  &depth_cue, &transform_flags);

    if (ON_SCREEN(projected[0]) | ON_SCREEN(projected[1]) |
        ON_SCREEN(projected[2]) | ON_SCREEN(projected[3])) {
        display = displays[0];
        gradient_quad = display->packetCursor;
        display->packetCursor = gradient_quad + 1;
        SetPolyG4(gradient_quad);
        SetSemiTrans(gradient_quad, GPU_SEMITRANS_ON);

        gradient_quad->red0 = gradient_quad->green0 = gradient_quad->blue0 = gradient_quad->red1 =
            gradient_quad->green1 = gradient_quad->red2 = gradient_quad->green2 = gradient_quad->blue2 =
                gradient_quad->red3 = gradient_quad->green3 = 0;
        gradient_quad->blue1 = gradient_quad->blue3 = 0x40;

        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&gradient_quad->x0 = projected[0].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&gradient_quad->x1 = projected[1].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&gradient_quad->x2 = projected[2].xy.word;
        /* BYTES: x and y are copied together as one word; copying the members separately does not match. */
        *(u32 *)&gradient_quad->x3 = projected[3].xy.word;
        AddPrim(&displays[0]->orderTag[model->ordering_depth], gradient_quad);

        display = displays[0];
        draw_mode = display->packetCursor;
        display->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 320, 0), NULL);
        AddPrim(&displays[0]->orderTag[model->ordering_depth], draw_mode);
    }
}
