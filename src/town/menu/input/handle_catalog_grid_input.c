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
#include "shared/pad_state.h"

/* Handles input to update object selections, action states, and exit behavior. */
void handle_catalog_grid_input(CatalogDisplay *display) {
    GameWork *input_state = &g_game_work;
    u32 input_flags;
    u32 first_frame;
    u32 column;
    u32 start_frame;
    u8 active_entry;
    u8 alternate_entry;
    u8 selected_entry;
    s32 part_index;
    ItemMenuPart **display_parts;

    input_flags = input_state->controller.pressed;
    if (input_flags & PAD_CROSS) {
        s32 slot_index;

        if (!is_catalog_entry_available(display->selected_entry)) {
            return;
        }
        SD_Call(AUDIO_CATALOG_PAGE_TURN);
        slot_index = display->active_detail_slot;
        selected_entry = display->selected_entry;
        active_entry = display->loaded_detail_entries[slot_index];
        if (active_entry == selected_entry) {
            display->phase = CATALOG_OPEN_DETAIL;
            display->transition_frame = 1;
            display->transition_duration = 25;
            return;
        }
        slot_index ^= 1;
        alternate_entry = display->loaded_detail_entries[slot_index];
        if (alternate_entry == selected_entry) {
            display->active_detail_slot = slot_index;
            select_active_and_alternate_catalog_values(display);
            display->phase = CATALOG_OPEN_DETAIL;
            display->transition_frame = 1;
            display->transition_duration = 25;
            return;
        }
        if (active_entry != CATALOG_EMPTY_SLOT && alternate_entry == CATALOG_EMPTY_SLOT) {
            display->active_detail_slot = slot_index;
            select_active_and_alternate_catalog_values(display);
            display->phase = CATALOG_LOAD_DETAIL;
            display->texture_load_phase = CATALOG_TEXTURE_REQUEST;
            return;
        }
        display->phase = CATALOG_LOAD_DETAIL;
        display->texture_load_phase = CATALOG_TEXTURE_REQUEST;
        return;
    }

    if (input_flags & PAD_CIRCLE) {
        SD_Call(AUDIO_CATALOG_CLOSE);
        if (current_scene == SCENE_PLACE_RUN) {
            create_deferred_resource_transition_task(DEFERRED_FADE_IN, 0, NULL, NULL);
            display_parts = catalog_display_node_slots;
            for (part_index = 0; part_index < CATALOG_PART_COUNT; part_index++) {
                display_parts[part_index]->handler = NULL;
            }
            display->owner->flags |= NODE_TASK_DONE;
            release_null_terminated_entries(display->allocations);
            NODE_MARK_REMOVE(display);
            remove_scene_runtime_callback();
            animation_tick_scale = ANIMATION_TWO_FIELDS;
            return;
        }
    }

    input_flags = input_state->controller.pressed;
    if (input_flags & PAD_LEFT) {
        u8 left_page;
        s32 unwrapped_page;

        if (display->column_index == CATALOG_LEFT_COLUMN) {
            display->page_index += 3;
            unwrapped_page = display->page_index;
            display->page_index = unwrapped_page & CATALOG_PAGE_MASK;
        }
        left_page = display->page_index;
        display->column_index ^= 1;
        if ((left_page == CATALOG_FINAL_PAGE) && (display->final_page_locked != 0)) {
            display->page_index = CATALOG_LAST_FULL_PAGE;
        }
        display->phase = CATALOG_GRID_BEGIN;
        return;
    }
    if (input_flags & PAD_RIGHT) {
        u8 right_page;
        s32 unwrapped_page;

        if (display->column_index != CATALOG_LEFT_COLUMN) {
            display->page_index += 1;
            unwrapped_page = display->page_index;
            display->page_index = unwrapped_page & CATALOG_PAGE_MASK;
        }
        right_page = display->page_index;
        display->column_index ^= 1;
        if ((right_page == CATALOG_FINAL_PAGE) && (display->final_page_locked != 0)) {
            display->page_index = CATALOG_FIRST_PAGE;
        }
        display->phase = CATALOG_GRID_BEGIN;
        return;
    }

    input_flags = input_state->controller.held;
    if (input_flags & PAD_UP) {
        if (display->page_index != CATALOG_FINAL_PAGE) {
            u32 frame_or_row;
            s32 old_up_row;
            s32 raw_row;

            frame_or_row = 1;
            display->transition_frame = frame_or_row;
            frame_or_row = display->row_index;
            old_up_row = frame_or_row;
            frame_or_row += 7;
            display->row_index = frame_or_row;
            display->transition_duration = 4;
            raw_row = display->row_index;
            display->row_index = raw_row & CATALOG_ROW_MASK;
            display->previous_row_index = old_up_row;
            if (display->row_index != 7) {
                display->phase = CATALOG_GRID_MOVE;
                return;
            }
            column = display->column_index;
            display->phase = CATALOG_GRID_MOVE_COLUMN;
            display->column_index = column ^ 1;
            return;
        }
    } else {
        if (!(input_flags & PAD_DOWN)) {
            return;
        }
        first_frame = 1;
        if (display->page_index != CATALOG_FINAL_PAGE) {
            u32 row;
            s32 old_down_row;
            s32 raw_row;

            row = display->row_index;
            old_down_row = row;
            row += 1;
            display->row_index = row;
            display->transition_frame = first_frame;
            raw_row = display->row_index;
            display->row_index = raw_row & CATALOG_ROW_MASK;
            display->previous_row_index = old_down_row;
            display->transition_duration = 4;
            if (display->row_index == 0) {
                column = display->column_index;
                display->phase = CATALOG_GRID_MOVE_COLUMN;
                display->column_index = column ^ 1;
                return;
            }
            display->phase = CATALOG_GRID_MOVE;
            return;
        }
    }
    start_frame = CATALOG_CURSOR_NUMBER;
    display->transition_frame = start_frame;
    display->transition_duration = 4;
    display->phase = CATALOG_GRID_MOVE_LAST_PAGE;
    display->column_index ^= 1;
}
