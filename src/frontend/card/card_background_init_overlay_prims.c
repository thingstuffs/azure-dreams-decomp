#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"

/* Build the shaded fan followed by its terminating draw mode. */
void *card_background_init_overlay_prims(EllipseFanCommand *fan) {
    DrawModeCommand *mode;
    s32 *words = (s32 *)0x80408CD0;
    s32 extent;
    s32 center_color;
    s32 edge_color;
    void *end;

    fan->opcode = 0xB0;
    extent = words[0];
    fan->extent = extent;
    center_color = words[2];
    edge_color = words[1];
    fan->opcode |= 2;
    fan->flags |= 0x40;
    fan->center_color = center_color;
    fan->edge_color = edge_color;
    fan++;
    mode = (DrawModeCommand *)fan;
    mode->opcode = 0x81;
    mode->tpage = 0x20;
    end = mode + 1;
    mode->dither = 0;
    mode->flags |= 0x80;
    return end;
}
