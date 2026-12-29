#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"
#include "main/data.h"
#include "frontend/libcard/message.h"

/* Builds four drawing packets between state packets and returns the buffer end. */
void *card_background_build_border_packets(CommandSlot *slot, s32 width, s32 height) {
    s32 packet_index;

    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = 0;
    slot++;
    packet_index = 0;
    while (packet_index < 4) {
        slot->color.code = GPU_POLY_G4;
        slot->color.color = 0x9CBCBC;
        slot[1].colors.vertex1_color = 0x9CBCBC;
        slot[1].colors.vertex2_color = 0x9CBCBC;
        slot[1].colors.vertex3_color = 0x8C9C9C;
        slot->color.width = width / 2;
        slot->color.height = height / 2;
        slot->color.flags = card_background_border_packet_tag_bytes[packet_index];
        packet_index += 1;
        slot += 2;
    }
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = 1;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
