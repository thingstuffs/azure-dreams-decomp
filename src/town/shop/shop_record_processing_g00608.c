/* Shop record processing. */
#include "town/shop/shop_record_processing_g00608.h"
#include "town/shop.h"
#include "engine/texture.h"
#include "slus/display_commands.h"
#include "sdk/libgpu.h"

/* Fills the translucent flat quad for a rectangle and the draw mode after it that ends the list
 * (a FlatQuadCommands). */
void initialize_shop_display_records(CommandSlot *slot, const RECT *rect) {
    u8 width;
    u8 height;

    slot->color.code = GPU_POLY_F4 | GPU_CODE_SEMI_TRANS;
    width = rect->w;
    slot->color.width = width;
    height = rect->h;
    slot->color.color = 0x401010;
    slot->color.height = height;
    slot->color.x = rect->x;
    slot->color.y = rect->y;

    slot++;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0;
    slot->mode.dither = GPU_DITHER_ON;
    slot->mode.flags |= DISPLAY_LAST;
}

/* Build the shop header with a translucent flat quad behind the two-color panel. */
void build_shop_panel_records(ShopPanelCommands *panel) {
    build_panel_rectangle_packets(panel->frame.slots, &shop_panel_rect_spec);
    initialize_shop_display_records(panel->shade.slots, &shop_panel_rect_spec);
}
