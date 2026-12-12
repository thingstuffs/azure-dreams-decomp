#include "common.h"
#include "engine/menu.h"

/* Resets both leaf records for six slots to default field values and gray colors. */
void reset_menu_slot_leaf_records(void *slots)
{
    s32 slot_index;
    MenuSelectionWidgets *widgets = (MenuSelectionWidgets *)slots;

    for (slot_index = 0; slot_index < 6; slot_index++) {
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->fields.x = 0;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->fields.x = 0x1E;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->color.r = 0x58;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->color.g = 0x58;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->color.b = 0x58;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->color.r = 0x58;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->color.g = 0x58;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->color.b = 0x58;
    }
}
