#include "frontend/card.h"
#include "frontend/card/slot_details.h"
#include "common.h"

/* Builds the menu drawing and assigns screen positions and sources to its four entries. */
void initialize_menu_item_positions(CardDevSlotDetails *panel) {
    CardShadedPanelPackets *storage = &panel->border_packets;
    CardDevMenuEntry *item;
    card_background_build_border_packets(storage, 0xF8, 0x48);
    item = panel->entries[3];
    item->display.block->fields.x = 0xA0; item->display.block->fields.y = 0xB0; item->display.draw_commands = storage;
    item = panel->entries[0];
    item->display.block->fields.x = 0x60; item->display.block->fields.y = 0x88; item->display.draw_commands = card_dev_slot_details_piece_0_parts;
    item = panel->entries[1];
    item->display.block->fields.x = 0xD0; item->display.block->fields.y = 0x88; item->display.draw_commands = card_dev_slot_details_piece_1_parts;
    item = panel->entries[2];
    item->display.block->fields.x = 0x20; item->display.block->fields.y = 0x88; item->display.draw_commands = card_dev_slot_details_piece_2_parts;
}
