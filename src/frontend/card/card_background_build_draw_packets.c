#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "sdk/libgpu.h"

/* Initializes four drawing packets and returns the next free packet. */
CommandSlot *card_background_build_draw_packets(CommandSlot *slot) {
    CommandSlot *next_slot;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_OFF;
    slot++;

    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.x = 0;
    slot->window.y = 0;
    slot->window.width_minus_one = 0xFF;
    slot->window.height_minus_one = 0xFF;
    slot++;

    slot->part.code = GPU_POLY_FT4;
    slot->part.tpage = card_server_GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF, 0x380, 0x100);
    slot->part.clut = card_server_GetClut(0, BACKDROP_CLUT_ROW);
    slot->part.rect.u0 = 0;
    slot->part.rect.v0 = 0;
    slot->part.rect.width = 0xA0;
    slot->part.rect.height = 0x70;
    slot++;

    next_slot = slot + 1;
    slot->window.x = 0x70;
    slot->window.y = 0xE0;
    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.width_minus_one = 8;
    slot->window.height_minus_one = 8;
    slot->window.flags = DISPLAY_LAST;
    return next_slot;
}
