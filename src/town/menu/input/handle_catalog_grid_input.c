#include "common.h"
#include "shared/runtime_dispatch.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "engine/scene.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_parts.h"
#include "engine/item.h"
#include "town/scene.h"
#include "slus.h"
#include "slus/animation_tick_data.h"
#include "dungeon/menu.h"

/* Handles input to update object selections, action states, and exit behavior. */
void handle_catalog_grid_input(CatalogDisplay *display)
{
    GameWork *input_state = &g_game_work;
    u32 input_flags;
    u32 side_value;
    u8 active_value;
    u8 alternate_value;
    u8 target_value;
    s32 entry_index;
    ItemMenuPart **reset_entries;

    input_flags = ((u32)input_state->pressed_buttons);
    if (input_flags & 0x40) {
        s32 slot_index;

        if (!is_catalog_entry_available(display->selected_entry)) {
            return;
        }
        SD_Call(0x702);
        slot_index = display->active_detail_slot;
        target_value = display->selected_entry;
        active_value = display->choices[slot_index];
        if (active_value == target_value) {
            display->phase = 6;
            display->transition_frame = 1;
            display->transition_duration = 0x19;
            return;
        }
        slot_index ^= 1;
        alternate_value = display->choices[slot_index];
        if (alternate_value == target_value) {
            display->active_detail_slot = slot_index;
            select_paired_value_tables(display);
            display->phase = 6;
            display->transition_frame = 1;
            display->transition_duration = 0x19;
            return;
        }
        if (active_value != 0xFF && alternate_value == 0xFF) {
            display->active_detail_slot = slot_index;
            select_paired_value_tables(display);
            display->phase = 5;
            display->texture_load_phase = 0;
            return;
        }
        display->phase = 5;
        display->texture_load_phase = 0;
        return;
    }

    if (input_flags & 0x20) {
        SD_Call(0x700);
        if (scene_mode_code == 0x17) {
            create_deferred_resource_transition_task(0, 0, 0, 0);
            reset_entries = catalog_display_node_slots;
            for (entry_index = 0; entry_index < 98; entry_index++) {
                reset_entries[entry_index]->handler = 0;
            }
            display->owner->flags |= 0x2000;
            release_null_terminated_entries(display->allocations);
            NODE_MARK_REMOVE(display);
            remove_scene_runtime_callback();
            animation_tick_scale = 2;
            return;
        }
    }

    input_flags = ((u32)input_state->pressed_buttons);
    if (input_flags & 0x8000) {
        u8 selection_group;
        s32 group;

        if (display->column_index == 0) {
            display->page_index += 3;
            group = display->page_index;
            display->page_index = group & 3;
        }
        selection_group = display->page_index;
        display->column_index ^= 1;
        if ((selection_group == 3) && (display->final_page_locked != 0)) {
            display->page_index = 2;
        }
        display->phase = 0;
        return;
    }
    if (input_flags & 0x2000) {
        u8 selection_group;
        s32 group;

        if (display->column_index != 0) {
            display->page_index += 1;
            group = display->page_index;
            display->page_index = group & 3;
        }
        selection_group = display->page_index;
        display->column_index ^= 1;
        if ((selection_group == 3) && (display->final_page_locked != 0)) {
            display->page_index = 0;
        }
        display->phase = 0;
        return;
    }

    input_flags = ((u32)input_state->buttons);
    if (input_flags & 0x1000) {
        if (display->page_index != 3) {
            u32 selection_value;
            s32 previous_selection;
            s32 masked;

            selection_value = 1;
            display->transition_frame = selection_value;
            selection_value = display->row_index;
            previous_selection = selection_value;
            selection_value += 7;
            display->row_index = selection_value;
            display->transition_duration = 4;
            masked = display->row_index;
            display->row_index = masked & 7;
            display->previous_row_index = previous_selection;
            if (display->row_index != 7) {
                display->phase = 2;
                return;
            }
            side_value = display->column_index;
            display->phase = 3;
            display->column_index = side_value ^ 1;
            return;
        }
    } else {
        if (!(input_flags & 0x4000)) {
            return;
        }
        input_flags = 1;
        if (display->page_index != 3) {
            u32 selection_value;
            s32 previous_selection;
            s32 masked;

            selection_value = display->row_index;
            previous_selection = selection_value;
            selection_value += 1;
            display->row_index = selection_value;
            display->transition_frame = input_flags;
            masked = display->row_index;
            display->row_index = masked & 7;
            display->previous_row_index = previous_selection;
            display->transition_duration = 4;
            if (display->row_index == 0) {
                side_value = display->column_index;
                display->phase = 3;
                display->column_index = side_value ^ 1;
                return;
            }
            display->phase = 2;
            return;
        }
    }
    side_value = 1;
    display->transition_frame = side_value;
    display->transition_duration = 4;
    display->phase = 4;
    display->column_index ^= 1;
}
