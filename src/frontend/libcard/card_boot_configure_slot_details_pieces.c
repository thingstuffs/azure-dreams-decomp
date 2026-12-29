#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"

/* Build and position the shaded slot details panel and place its three fixed graphics. */
void card_boot_configure_slot_details_pieces(CardBootSlotDetails *panel) {
    CommandSlot *panel_packets;
    CardChoiceDisplayNode *piece;

    panel_packets = panel->panel_packets.slots;
    card_boot_build_shaded_panel_packets(panel_packets, 0xF8, 0x48);

    piece = panel->pointers[CARD_DETAIL_PANEL];
    piece->block->fields.x = 0xA0;
    piece->block->fields.y = 0xB0;
    piece->draw_commands = panel_packets;

    piece = panel->pointers[CARD_DETAIL_CENTER_TRIM];
    piece->block->fields.x = 0x60;
    piece->block->fields.y = 0x88;
    piece->draw_commands = &card_boot_slot_details_piece_0_parts;

    piece = panel->pointers[CARD_DETAIL_RIGHT_TRIM];
    piece->block->fields.x = 0xD0;
    piece->block->fields.y = 0x88;
    piece->draw_commands = &card_boot_slot_details_piece_1_parts;

    piece = panel->pointers[CARD_DETAIL_LEFT_TRIM];
    piece->block->fields.x = 0x20;
    piece->block->fields.y = 0x88;
    piece->draw_commands = &card_boot_slot_details_piece_2_parts;
}
