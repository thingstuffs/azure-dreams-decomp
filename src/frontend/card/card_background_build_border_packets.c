#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"
#include "main/data.h"
#include "frontend/libcard/message.h"
#include "sdk/libgpu.h"

/* Builds four drawing packets between state packets and returns the buffer end. */
void *card_background_build_border_packets(CommandSlot *slot, s32 width, s32 height) {
    s32 packet_index;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_OFF;
    slot++;
    packet_index = 0;
    while (packet_index < CARD_PANEL_QUADS) {
        slot->color.code = GPU_POLY_G4;
        slot->color.color = CARD_PANEL_MAIN_RGB;
        slot[1].colors.vertex1_color = CARD_PANEL_MAIN_RGB;
        slot[1].colors.vertex2_color = CARD_PANEL_MAIN_RGB;
        slot[1].colors.vertex3_color = CARD_PANEL_DARK_RGB;
        slot->color.width = width / 2;
        slot->color.height = height / 2;
        slot->color.flags = card_background_border_packet_tag_bytes[packet_index];
        packet_index += 1;
        slot += DISPLAY_SHADED_SLOTS;
    }
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_ON;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
