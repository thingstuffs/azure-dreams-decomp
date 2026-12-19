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
void handle_catalog_grid_input(CatalogDisplay *object)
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

        if (!is_catalog_entry_available(object->selected_entry)) {
            return;
        }
        SD_Call(0x702);
        slot_index = object->active_detail_slot;
        target_value = object->selected_entry;
        active_value = object->choices[slot_index];
        if (active_value == target_value) {
            object->phase = 6;
            object->transition_frame = 1;
            object->transition_duration = 0x19;
            return;
        }
        slot_index ^= 1;
        alternate_value = object->choices[slot_index];
        if (alternate_value == target_value) {
            object->active_detail_slot = slot_index;
            select_paired_value_tables(object);
            object->phase = 6;
            object->transition_frame = 1;
            object->transition_duration = 0x19;
            return;
        }
        if (active_value != 0xFF && alternate_value == 0xFF) {
            object->active_detail_slot = slot_index;
            select_paired_value_tables(object);
            object->phase = 5;
            object->texture_load_phase = 0;
            return;
        }
        object->phase = 5;
        object->texture_load_phase = 0;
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
            object->owner->flags |= 0x2000;
            release_null_terminated_entries(object->allocations);
            NODE_HEADER(object)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            remove_scene_runtime_callback();
            animation_tick_scale = 2;
            return;
        }
    }

    input_flags = ((u32)input_state->pressed_buttons);
    if (input_flags & 0x8000) {
        u8 selection_group;
        s32 group;

        if (object->column_index == 0) {
            object->page_index += 3;
            group = object->page_index;
            object->page_index = group & 3;
        }
        selection_group = object->page_index;
        object->column_index ^= 1;
        if ((selection_group == 3) && (object->final_page_locked != 0)) {
            object->page_index = 2;
        }
        object->phase = 0;
        return;
    }
    if (input_flags & 0x2000) {
        u8 selection_group;
        s32 group;

        if (object->column_index != 0) {
            object->page_index += 1;
            group = object->page_index;
            object->page_index = group & 3;
        }
        selection_group = object->page_index;
        object->column_index ^= 1;
        if ((selection_group == 3) && (object->final_page_locked != 0)) {
            object->page_index = 0;
        }
        object->phase = 0;
        return;
    }

    input_flags = ((u32)input_state->buttons);
    if (input_flags & 0x1000) {
        if (object->page_index != 3) {
            u32 selection_value;
            s32 previous_selection;
            s32 masked;

            selection_value = 1;
            (*&object->transition_frame) = selection_value;
            selection_value = object->row_index;
            previous_selection = selection_value;
            selection_value += 7;
            object->row_index = selection_value;
            object->transition_duration = 4;
            masked = object->row_index;
            object->row_index = masked & 7;
            object->previous_row_index = previous_selection;
            if ((*&object->row_index) != 7) {
                object->phase = 2;
                return;
            }
            side_value = object->column_index;
            object->phase = 3;
            object->column_index = side_value ^ 1;
            return;
        }
    } else {
        if (!(input_flags & 0x4000)) {
            return;
        }
        input_flags = 1;
        if (object->page_index != 3) {
            u32 selection_value;
            s32 previous_selection;
            s32 masked;

            selection_value = object->row_index;
            previous_selection = selection_value;
            selection_value += 1;
            object->row_index = selection_value;
            object->transition_frame = input_flags;
            masked = object->row_index;
            object->row_index = masked & 7;
            object->previous_row_index = previous_selection;
            object->transition_duration = 4;
            if ((*&object->row_index) == 0) {
                side_value = object->column_index;
                object->phase = 3;
                object->column_index = side_value ^ 1;
                return;
            }
            object->phase = 2;
            return;
        }
    }
    side_value = 1;
    object->transition_frame = side_value;
    object->transition_duration = 4;
    object->phase = 4;
    object->column_index = object->column_index ^ 1;
}
