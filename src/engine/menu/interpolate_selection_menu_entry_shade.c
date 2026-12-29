#include "common.h"
#include "shared/menu_display.h"
#include "engine/menu.h"
#include "slus/data.h"

/* Interpolates table values and fills each entry's three-byte buffer with the result. */
void interpolate_selection_menu_entry_shade(AnimatedSelectionMenuBody *menu)
{
    s32 entry_index;
    u8 *key_row;
    s32 start_value;
    s32 end_value;
    s32 value_delta;
    ObjectNodeHeader *entry;
    MenuDisplayNode *node;

    for (entry_index = 0; entry_index < menu->count; entry_index++) {
        entry = menu->entries[entry_index];
        key_row = selection_menu_animation_keys[entry_index];
        start_value = selection_menu_shade_keys[key_row[menu->previous_index] * 4];
        end_value = selection_menu_shade_keys[key_row[menu->selected_index] * 4];
        value_delta = (end_value - start_value) * menu->transition_tick / menu->transition_frames;

        node = menu_entry_display_head(entry);
        node->block->fields.color.c.r = start_value + value_delta;
        node->block->fields.color.c.g = node->block->fields.color.c.r;
        node->block->fields.color.c.b = node->block->fields.color.c.r;
    }
}
