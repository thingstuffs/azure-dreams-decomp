#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"

/* Initialize window data and configure the four window objects. */
void card_boot_configure_slot_details_pieces(CardBootSlotDetails *panel) {
    CommandSlot *panel_packets;
    CardBootSlotDetailsEntry *piece;

    panel_packets = panel->panel_packets.slots;
    card_boot_build_shaded_panel_packets(panel_packets, 0xF8, 0x48);

    piece = panel->pointers[3];
    piece->display.block->fields.x = 0xA0;
    piece->display.block->fields.y = 0xB0;
    piece->display.draw_commands = panel_packets;

    piece = panel->pointers[0];
    piece->display.block->fields.x = 0x60;
    piece->display.block->fields.y = 0x88;
    piece->display.draw_commands = &card_boot_slot_details_piece_0_parts;

    piece = panel->pointers[1];
    piece->display.block->fields.x = 0xD0;
    piece->display.block->fields.y = 0x88;
    piece->display.draw_commands = &card_boot_slot_details_piece_1_parts;

    piece = panel->pointers[2];
    piece->display.block->fields.x = 0x20;
    piece->display.block->fields.y = 0x88;
    piece->display.draw_commands = &card_boot_slot_details_piece_2_parts;
}
