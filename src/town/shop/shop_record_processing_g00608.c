/* Shop record processing. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800B3110. */
#include "town/shop/shop_record_processing_g00608.h"
#include "town/shop.h"
#include "engine/texture.h"
#include "slus/display_commands.h"

/* Fills the translucent flat quad for a rectangle and the draw mode after it that ends the list
 * (a FlatQuadCommands). */
void initialize_shop_display_records(ColorCommand *quad, const RECT *rect) {
    u8 width;
    u8 height;
    DrawModeCommand *end;

    quad->code = 0x2A;
    width = rect->w;
    quad->width = width;
    height = rect->h;
    quad->color = 0x401010;
    quad->height = height;
    quad->x = rect->x;
    quad->y = rect->y;

    quad++;
    end = (DrawModeCommand *)quad;
    end->opcode = 0x81;
    end->tpage = 0;
    end->dither = 1;
    end->flags |= 0x80;
}

/* Builds the shop window's header panel: the two-colour panel and the translucent quad over it. */
void build_shop_panel_records(ShopPanelCommands *panel) {
    build_panel_rectangle_packets(&panel->frame, &shop_panel_rect_spec);
    initialize_shop_display_records(&panel->shade.quad, &shop_panel_rect_spec);
}
