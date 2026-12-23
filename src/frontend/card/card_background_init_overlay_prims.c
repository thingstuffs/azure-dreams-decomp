#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "slus/display_commands.h"

/* Build the shaded fan followed by its terminating draw mode. */
void *card_background_init_overlay_prims(EllipseFanCommand *fan) {
    DrawModeCommand *mode;
    s32 center_color;
    s32 edge_color;

    fan->opcode = 0xB0;
    fan->extent = card_background_alternate_fan_defaults[0];
    center_color = card_background_alternate_fan_defaults[2];
    edge_color = card_background_alternate_fan_defaults[1];
    fan->opcode |= 2;
    fan->flags |= 0x40;
    fan->center_color = center_color;
    fan->edge_color = edge_color;
    fan++;
    mode = (DrawModeCommand *)fan;
    mode->opcode = 0x81;
    mode->tpage = 0x20;
    mode->dither = 0;
    mode->flags |= 0x80;
    return mode + 1;
}
