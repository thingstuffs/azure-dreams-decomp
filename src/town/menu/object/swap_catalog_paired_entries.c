#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/object.h"
#include "dungeon/menu.h"


/* Swaps paired entry values and node halfwords, toggles the state flag, and updates. */
void swap_catalog_paired_entries(CatalogDisplay *display) {
    ItemMenuPart **slots;
    ItemMenuPart **right_slot;
    ItemMenuPart **left_slot;
    ItemMenuPart *left_part;
    void *saved_handler;
    s32 slot_index;
    s16 saved_x;
    ItemMenuPart *right;
    ItemMenuPart *left;
    ItemMenuPartPosition *right_position;
    ItemMenuPartPosition *left_position;

    slot_index = 2;
    slots = catalog_display_node_slots;
    right_slot = slots + 0x10;
    left_slot = slots + 2;
    for (; slot_index < 0xE; left_slot++, slot_index++, right_slot++) {
        left_part = *left_slot;
        saved_handler = left_part->handler;
        left_part->handler = (*right_slot)->handler;
        (*right_slot)->handler = saved_handler;
    }
    right = catalog_display_node_slots[22];
    left = catalog_display_node_slots[8];
    right_position = right->position;
    left_position = left->position;
    saved_x = left_position->x;
    left_position->x = right_position->x;
    catalog_display_node_slots[22]->position->x = saved_x;
    display->active_detail_slot ^= 1;
    select_active_and_alternate_catalog_values(display);
}
