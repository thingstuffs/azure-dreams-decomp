#include "shared/menu_display.h"
#include "common.h"

#include "engine/menu.h"
#include "slus/data.h"

/* Interpolate table values into each target's fields with scales of 30 and 12 and fixed offsets. */
void interpolate_selection_menu_entry_coordinates(AnimatedSelectionMenuBody *menu)
{
    s32 entry_index;
    u8 *value_row;
    AnimatedSelectionEntry **entry_slot;
    s32 start_value;
    s32 value_delta;
    s32 scaled_weight;
    s32 offset;
    s32 second_offset;
    s32 target_value;
    MenuDisplayBlock *target;
    MenuDisplayNode *obj;

    for (entry_index = 0; entry_index < menu->count; entry_index++) {
        entry_slot = (AnimatedSelectionEntry **)menu + entry_index;
        value_row = selection_menu_animation_keys[entry_index];
        start_value = value_row[menu->previous_index];
        value_delta = value_row[menu->selected_index] - start_value;

        scaled_weight = menu->transition_tick * 30;
        offset = (value_delta * scaled_weight) / menu->transition_frames;
        obj = entry_slot[1]->display;
        target_value = start_value * 30;
        second_offset = offset + 0x200;
        target_value += second_offset;
        obj->block->fields.depth = target_value;

        scaled_weight = menu->transition_tick * 12;
        second_offset = (value_delta * scaled_weight) / menu->transition_frames;

        target = obj->block;
        target_value = start_value * 12;
        offset = second_offset - 0x40;
        target_value += offset;
        target->fields.y = target_value;

    }
}
