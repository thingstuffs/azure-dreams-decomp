#include "common.h"
#include "engine/menu/backdrop.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/display_commands.h"

/* Initializes four primitive records and returns the next free record. */
Prim12 *init_tpage_prims(Prim12 *prim) {
    prim->code = DISPLAY_TEXTURE_WINDOW;
    prim->u = 0;
    prim->v = 0;
    prim->width = 0xFF;
    prim->height = 0xFF;
    prim++;

    prim->code = GPU_POLY_FT4;
    prim->tpage = GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF, 0x380, 0x100);
    prim->clut_or_dither = GetClut(0, 0x1F5);
    prim->width = 0xA0;
    prim->u = 0;
    prim->v = 0;
    prim->height = 0x70;
    prim++;

    prim->u = 0x70;
    prim->v = 0xE0;
    prim->code = DISPLAY_TEXTURE_WINDOW;
    prim->width = 8;
    prim->height = 8;
    prim++;

    prim->code = DISPLAY_DRAW_MODE;
    prim->tpage = 0x20;
    prim->clut_or_dither = 0;
    prim->flags = DISPLAY_LAST;
    return prim + 1;
}
