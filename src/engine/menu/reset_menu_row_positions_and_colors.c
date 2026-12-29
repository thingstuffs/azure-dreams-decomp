#include "common.h"
#include "engine/menu.h"

enum { SELECTION_ENTRY_COUNT = 6 };

/* For all six menu rows, reset the first and secondary parts to x positions 0 and 30 and tint both gray. */
void reset_menu_row_positions_and_colors(MenuSelectionWidgets *widgets)
{
    s32 slot_index;

    for (slot_index = 0; slot_index < SELECTION_ENTRY_COUNT; slot_index++) {
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->fields.x = 0;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->fields.x = 0x1E;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->fields.color.c.r = SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->fields.color.c.g = SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_SECONDARY_ENTRY + slot_index]->block->fields.color.c.b = SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->fields.color.c.r = SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->fields.color.c.g = SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + slot_index]->block->fields.color.c.b = SELECTION_BASE_SHADE;
    }
}
