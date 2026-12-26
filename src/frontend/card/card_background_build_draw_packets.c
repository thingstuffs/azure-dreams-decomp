#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Initializes four drawing packets and returns the next free packet. */
Prim12 *card_background_build_draw_packets(Prim12 *packet) {
    Prim12 *next_packet;

    packet->code = DISPLAY_DRAW_MODE;
    packet->tpage = 0x20;
    packet->clut_or_dither = 0;
    packet++;

    packet->code = DISPLAY_TEXTURE_WINDOW;
    packet->u = 0;
    packet->v = 0;
    packet->width = 0xFF;
    packet->height = 0xFF;
    packet++;

    packet->code = GPU_POLY_FT4;
    packet->tpage = GetTPage_80078570(1, 0, 0x380, 0x100);
    packet->clut_or_dither = GetClut_80078640(0, 0x1F5);
    packet->u = 0;
    packet->v = 0;
    packet->width = 0xA0;
    packet->height = 0x70;
    packet++;

    next_packet = packet + 1;
    packet->u = 0x70;
    packet->v = 0xE0;
    packet->code = DISPLAY_TEXTURE_WINDOW;
    packet->width = 8;
    packet->height = 8;
    packet->flags = DISPLAY_LAST;
    return next_packet;
}
