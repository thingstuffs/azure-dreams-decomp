#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "slus/display_commands.h"
#include "sdk/libgpu.h"

/* Build the shaded fan followed by its terminating draw mode. */
CommandSlot *card_background_init_overlay_prims(CommandSlot *slot) {
    s32 center_color;
    s32 edge_color;

    slot->fan.opcode = DISPLAY_SHADED_ELLIPSE;
    slot->fan.extent = card_background_alternate_fan_defaults.extent;
    center_color = card_background_alternate_fan_defaults.center_color;
    edge_color = card_background_alternate_fan_defaults.edge_color;
    slot->fan.opcode |= GPU_CODE_SEMI_TRANS;
    slot->fan.flags |= DISPLAY_QUARTER_ELLIPSE;
    slot->fan.center_color = center_color;
    slot[1].colors.vertex1_color = edge_color;
    slot += DISPLAY_SHADED_SLOTS;
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_OFF;
    slot->mode.flags |= DISPLAY_LAST;
    return slot + 1;
}
