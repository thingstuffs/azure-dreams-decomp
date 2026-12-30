#include "frontend/card.h"
#include "frontend/card/slot_details.h"
#include "common.h"

/* Builds the menu drawing and assigns screen positions and sources to its four entries. */
void init_menu_item_positions(CardDevSlotDetails *panel) {
    CommandSlot *storage = panel->border_packets.slots;
    CardDevMenuEntry *item;
    card_background_build_border_packets(storage, 248, 72);
    item = panel->entries[CARD_DETAIL_PANEL];
    item->display.block->fields.x = 160;
    item->display.block->fields.y = 176;
    item->display.draw_commands = storage;
    item = panel->entries[CARD_DETAIL_CENTER_TRIM];
    item->display.block->fields.x = 96;
    item->display.block->fields.y = 136;
    item->display.draw_commands = card_dev_slot_details_piece_0_parts;
    item = panel->entries[CARD_DETAIL_RIGHT_TRIM];
    item->display.block->fields.x = 208;
    item->display.block->fields.y = 136;
    item->display.draw_commands = card_dev_slot_details_piece_1_parts;
    item = panel->entries[CARD_DETAIL_LEFT_TRIM];
    item->display.block->fields.x = 32;
    item->display.block->fields.y = 136;
    item->display.draw_commands = card_dev_slot_details_piece_2_parts;
}
