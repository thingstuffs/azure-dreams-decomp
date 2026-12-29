#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Initializes four drawing packets and returns the next free packet. */
CommandSlot *card_background_build_draw_packets(CommandSlot *slot) {
    CommandSlot *next_slot;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x20;
    slot->mode.dither = 0;
    slot++;

    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.x = 0;
    slot->window.y = 0;
    slot->window.width_minus_one = 0xFF;
    slot->window.height_minus_one = 0xFF;
    slot++;

    slot->part.code = GPU_POLY_FT4;
    slot->part.tpage = GetTPage_80078570(1, 0, 0x380, 0x100);
    slot->part.clut = GetClut_80078640(0, 0x1F5);
    slot->part.u0 = 0;
    slot->part.v0 = 0;
    slot->part.width = 0xA0;
    slot->part.height = 0x70;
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
