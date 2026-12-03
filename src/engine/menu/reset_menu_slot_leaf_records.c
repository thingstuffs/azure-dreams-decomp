#include "common.h"
#include "engine/menu.h"

/* Resets both leaf records for six slots to default field values and gray colors. */
void reset_menu_slot_leaf_records(void *slots)
{
    s32 slot_index;
    MenuSelectionWidgets *widgets = (MenuSelectionWidgets *)slots;

    for (slot_index = 0; slot_index < 6; slot_index++) {
        widgets->entries[slot_index]->block->fields.x = 0;
        widgets->secondary_entries[slot_index]->block->fields.x = 0x1E;
        widgets->secondary_entries[slot_index]->block->color.r = 0x58;
        widgets->secondary_entries[slot_index]->block->color.g = 0x58;
        widgets->secondary_entries[slot_index]->block->color.b = 0x58;
        widgets->entries[slot_index]->block->color.r = 0x58;
        widgets->entries[slot_index]->block->color.g = 0x58;
        widgets->entries[slot_index]->block->color.b = 0x58;
    }
}
