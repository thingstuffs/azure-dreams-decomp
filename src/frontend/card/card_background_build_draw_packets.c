#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Initializes four drawing packets and returns the next free packet. */
MainPacket12 *card_background_build_draw_packets(MainPacket12 *packet) {
    MainPacket12 *next_packet;

    packet->code = 0x81;
    packet->x = 0x20;
    packet->y = 0;
    packet++;

    packet->code = 0x80;
    packet->r = 0;
    packet->g = 0;
    packet->b = 0xFF;
    packet->a = 0xFF;
    packet++;

    packet->code = 0x2C;
    packet->x = GetTPage_80078570(1, 0, 0x380, 0x100);
    packet->y = GetClut_80078640(0, 0x1F5);
    packet->r = 0;
    packet->g = 0;
    packet->b = 0xA0;
    packet->a = 0x70;
    packet++;

    next_packet = packet + 1;
    packet->r = 0x70;
    packet->g = 0xE0;
    packet->code = 0x80;
    packet->b = 8;
    packet->a = 8;
    packet->tag = 0x80;
    return next_packet;
}
