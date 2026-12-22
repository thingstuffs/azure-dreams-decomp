#include "frontend/card.h"
#include "frontend/card/slot_details.h"
#include "common.h"

extern u8 D_800841DC[], D_8008423C[], D_8008429C[];
/* Builds the menu drawing and assigns screen positions and sources to its four entries. */
void initialize_menu_item_positions(CardDevSlotDetails *panel) {
    CardShadedPanelPackets *storage = &panel->border_packets;
    CardDevMenuEntry *item;
    build_drawing(storage, 0xF8, 0x48);
    item = panel->entries[3];
    item->display.block->fields.x = 0xA0; item->display.block->fields.y = 0xB0; item->display.payload.data = storage;
    item = panel->entries[0];
    item->display.block->fields.x = 0x60; item->display.block->fields.y = 0x88; item->display.payload.data = D_800841DC;
    item = panel->entries[1];
    item->display.block->fields.x = 0xD0; item->display.block->fields.y = 0x88; item->display.payload.data = D_8008423C;
    item = panel->entries[2];
    item->display.block->fields.x = 0x20; item->display.block->fields.y = 0x88; item->display.payload.data = D_8008429C;
}
