#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"
#include "main/data.h"

/* Build the shaded fan followed by its terminating draw mode. */
void *card_background_init_selected_prims(EllipseFanCommand *fan) {
    DrawModeCommand *mode;
    s32 extent;
    s32 center_color;
    s32 edge_color;
    void *end;

    fan->opcode = 0xB0;
    extent = card_background_fan_defaults[0];
    fan->extent = extent;
    center_color = card_background_fan_defaults[2];
    edge_color = card_background_fan_defaults[1];
    fan->opcode |= 2;
    fan->flags |= 0x41;
    fan->center_color = center_color;
    fan->edge_color = edge_color;
    fan++;
    /* BYTES: advancing past the fan before treating the next command as draw mode keeps the template stores ahead of the mode stores. */
    mode = (DrawModeCommand *)fan;
    mode->opcode = 0x81;
    mode->tpage = 0x20;
    end = mode + 1;
    mode->dither = 0;
    mode->flags |= 0x80;
    return end;
}
