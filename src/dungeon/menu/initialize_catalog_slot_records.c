#include "common.h"
#include "shared/item_menu.h"
#include "dungeon/menu.h"
#include "town/menu/catalog_parts.h"

/* Slots 14 through 27 use the frame layout. The last two override the default vector. */
void initialize_catalog_slot_records(void) {
    ItemMenuPart **slot_base;
    ItemMenuPart **slot;
    CatalogFrameEntry *record;
    s32 slot_index;
    s32 default_x;
    s16 default_y;

    slot_index = 0;
    default_x = 0x10;
    default_y = 0xE0;
    slot_base = catalog_display_node_slots;
    slot = slot_base + 14;
    for (; slot_index < 14; slot_index++) {
        record = &catalog_frame_layout[slot_index];
        (*slot)->handler = 0;
        (*slot)->position->x = record->x;
        (*slot)->position->y = record->y;
        (*slot)->vector->position.offset_x = default_x;
        (*slot)->vector->position.offset_y = default_y;
        slot += 1;
    }

    {
        ItemMenuPart **slots;
        CatalogFrameEntry *records;
        ItemMenuPart *current;

        slots = catalog_display_node_slots;
        records = catalog_frame_layout;
        current = slots[26];
        current->vector->position.offset_x = records[12].x;
        slots[26]->vector->position.offset_y = records[12].y;
        slots[27]->vector->position.offset_x = records[13].x;
        slots[27]->vector->position.offset_y = records[13].y;
    }
}
