#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/libcard/message.h"

/* Builds four drawing packets between state packets and returns the buffer end. */
void *card_background_build_border_packets(CardShadedPanelPackets *packets, s32 width, s32 height) {
    u8 *packet = (u8 *)packets;
    CardShadedPanelQuad *quad;
    CardPanelBoundary *end;
    s32 packet_index;

    packets->begin.opcode = 0x81;
    packets->begin.command_value = 0x20;
    packets->begin.end = 0;
    packet += sizeof(packets->begin);
    packet_index = 0;
    do {
        quad = (CardShadedPanelQuad *)packet;
        quad->opcode = 0x38;
        quad->color0 = 0x9CBCBC;
        quad->color1 = 0x9CBCBC;
        quad->color2 = 0x9CBCBC;
        quad->color3 = 0x8C9C9C;
        quad->half_width = (s8)(width / 2);
        quad->half_height = (s8)(height / 2);
        quad->id = card_background_border_packet_tag_bytes[packet_index];
        packet_index += 1;
        packet += sizeof(*quad);
    } while (packet_index < 4);
    end = (CardPanelBoundary *)packet;
    end->opcode = 0x81;
    end->command_value = 0x20;
    end->end = 1;
    end->id = 0x80;
    return end + 1;
}
