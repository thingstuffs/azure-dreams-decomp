#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/display_commands.h"

/* Initializes four primitive records and returns the next free record. */
CommandSlot *init_tpage_prims(CommandSlot *slot) {
    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.x = 0;
    slot->window.y = 0;
    slot->window.width_minus_one = 255;
    slot->window.height_minus_one = 255;
    slot++;

    slot->part.code = GPU_POLY_FT4;
    slot->part.tpage = GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF, 896, 256);
    slot->part.clut = GetClut(0, BACKDROP_CLUT_ROW);
    slot->part.rect.width = 160;
    slot->part.rect.u0 = 0;
    slot->part.rect.v0 = 0;
    slot->part.rect.height = 112;
    slot++;

    slot->window.x = 112;
    slot->window.y = 224;
    slot->window.code = DISPLAY_TEXTURE_WINDOW;
    slot->window.width_minus_one = 8;
    slot->window.height_minus_one = 8;
    slot++;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_OFF;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
