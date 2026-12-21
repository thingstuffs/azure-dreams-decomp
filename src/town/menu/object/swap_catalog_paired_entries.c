#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/object.h"
#include "dungeon/menu.h"


/* Swaps paired entry values and node halfwords, toggles the state flag, and updates. */
void swap_catalog_paired_entries(CatalogDisplay *state) {
    ItemMenuPart **slots;
    ItemMenuPart **right_slot;
    ItemMenuPart **left_slot;
    ItemMenuPart *left_part;
    void *saved_handler;
    s32 slot_index;
    s16 saved_x;
    ItemMenuPart *right;
    ItemMenuPart *left;
    ItemMenuPartPosition *right_value;
    ItemMenuPartPosition *left_value;

    slot_index = 2;
    slots = catalog_display_node_slots;
    right_slot = slots + 0x10;
    left_slot = slots + 2;
    do {
        left_part = *left_slot;
        left_slot += 1;
        saved_handler = left_part->handler;
        slot_index += 1;
        left_part->handler = (*right_slot)->handler;
        (*right_slot)->handler = saved_handler;
        right_slot += 1;
    } while (slot_index < 0xE);
    right = catalog_display_node_slots[22];
    left = catalog_display_node_slots[8];
    right_value = right->position;
    left_value = left->position;
    saved_x = left_value->x;
    left_value->x = right_value->x;
    catalog_display_node_slots[22]->position->x = saved_x;
    state->active_detail_slot = state->active_detail_slot ^ 1;
    select_paired_value_tables(state);
}
