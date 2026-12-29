#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/display_commands.h"

/* Initializes four primitive records and returns the next free record. */
CommandSlot *init_tpage_prims(CommandSlot *slot) {
    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.x = 0;
    slot->window.y = 0;
    slot->window.width_minus_one = 0xFF;
    slot->window.height_minus_one = 0xFF;
    slot++;

    slot->part.code = GPU_POLY_FT4;
    slot->part.tpage = GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF, 0x380, 0x100);
    slot->part.clut = GetClut(0, 0x1F5);
    slot->part.width = 0xA0;
    slot->part.u0 = 0;
    slot->part.v0 = 0;
    slot->part.height = 0x70;
    slot++;

    slot->window.x = 0x70;
    slot->window.y = 0xE0;
    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.width_minus_one = 8;
    slot->window.height_minus_one = 8;
    slot++;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x20;
    slot->mode.dither = 0;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
