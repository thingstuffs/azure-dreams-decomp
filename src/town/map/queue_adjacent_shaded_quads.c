#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "town/map.h"
#include "town/map/effect.h"

/* Queue each of two adjoining shaded quads if any of its corners is on the screen or just off it. */
void queue_adjacent_shaded_quads(SpriteLinkedScratch *strip) {
    POLY_G4 *poly;
    DR_MODE *tpage;
    GameWork *render_state_ptr = &g_game_work;

    if ((((u16)(strip->screen[0].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[0].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[1].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[1].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[2].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[2].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[3].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[3].point.y + 0x20) < 0x121))) {
        GpuContext *poly_state;
        GpuContext *tpage_state;

        poly_state = render_state_ptr->draw_buffer;
        poly = poly_state->packetCursor;
        poly_state->packetCursor = poly + 1;

        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red0 = 0x383838;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red1 = strip->ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red2 = 0x383838;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red3 = strip->previous_ring_color.word;
        SetPolyG4(poly);
        SetSemiTrans(poly, GPU_SEMITRANS_ON);

        addPrim(&strip->ordering_table[strip->ordering_depth], poly);

        poly->x0 = strip->screen[0].point.x;
        poly->y0 = strip->screen[0].point.y;
        poly->x1 = strip->screen[1].point.x;
        poly->y1 = strip->screen[1].point.y;
        poly->x2 = strip->screen[2].point.x;
        poly->y2 = strip->screen[2].point.y;
        poly->x3 = strip->screen[3].point.x;
        poly->y3 = strip->screen[3].point.y;

        tpage_state = render_state_ptr->draw_buffer;
        tpage = tpage_state->packetCursor;
        tpage_state->packetCursor = tpage + 1;
        SetDrawMode(tpage, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0), NULL);
        AddPrim(strip->ordering_table + strip->ordering_depth, tpage);
    }

    if ((((u16)(strip->screen[1].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[1].point.y + 0x20) < 0x121)) |
        (((u16)(strip->outer.point.x + 0x20) < 0x181) &&
         ((u16)(strip->outer.point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[3].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[3].point.y + 0x20) < 0x121)) |
        (((u16)(strip->previous_outer.point.x + 0x20) < 0x181) &&
         ((u16)(strip->previous_outer.point.y + 0x20) < 0x121))) {
        GpuContext *poly_state;
        GpuContext *tpage_state;

        poly_state = render_state_ptr->draw_buffer;
        poly = poly_state->packetCursor;
        poly_state->packetCursor = poly + 1;

        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red0 = strip->ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red1 = 0;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red2 = strip->previous_ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red3 = 0;
        SetPolyG4(poly);
        SetSemiTrans(poly, GPU_SEMITRANS_ON);

        addPrim(&strip->ordering_table[strip->ordering_depth], poly);

        poly->x0 = strip->screen[1].point.x;
        poly->y0 = strip->screen[1].point.y;
        poly->x1 = strip->outer.point.x;
        poly->y1 = strip->outer.point.y;
        poly->x2 = strip->screen[3].point.x;
        poly->y2 = strip->screen[3].point.y;
        poly->x3 = strip->previous_outer.point.x;
        poly->y3 = strip->previous_outer.point.y;

        tpage_state = render_state_ptr->draw_buffer;
        tpage = tpage_state->packetCursor;
        tpage_state->packetCursor = tpage + 1;
        SetDrawMode(tpage, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0), NULL);
        AddPrim(strip->ordering_table + strip->ordering_depth, tpage);
    }
}
