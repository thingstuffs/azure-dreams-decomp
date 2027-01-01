/* Paged menu records, cursor input, widget setup, resource lifetime, and drawing packets. */
#include "sdk/libc.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "shared/audio_commands.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "dungeon/menu.h"
#include "dungeon/item_view/name_entry_menu.h"
#include "dungeon/menu/state.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "engine/util/field_buffer.h"
#include "slus/data.h"
#include "shared/game_state.h"
#include "slus.h"
#include "shared/pad_state.h"
#include "shared/monster_ids.h"
#include "shared/item_menu.h"
#include "engine/util.h"
#include "shared/item_ids.h"

/* Hide the grid cursor and its decoration. */
void hide_grid_cursor_and_decoration(ItemMenuPart **parts) {
    parts[MENU_PART_GRID_MARKER]->handler = NULL;
    parts[MENU_PART_GRID_OUTLINE]->handler = NULL;
}

/* Restore the cursor marker and the frame around the chosen cell. */
void show_grid_cursor_and_decoration(ItemMenuPart **parts, ColorCommand *commands) {
    parts[MENU_PART_GRID_MARKER]->handler = menu_cursor_marker_widget_resource;
    parts[MENU_PART_GRID_OUTLINE]->handler = commands;
}

/* These dimensions describe the grid and the allocation of MenuPanelResource.page_text. */
enum NamePageLayout {
    NAME_PAGE_ROWS = 8, /* Each page holds up to this many names */
    NAME_PAGE_COLUMNS = 9, /* Moving vertically advances the cursor by one row of cells */
    NAME_PAGE_CELLS = 72, /* Cells on one page of the name entry */
    NAME_PAGE_BUFFER_BYTES = 0x91, /* Allocate space for all eight rows and a trailing null byte */
};

/* Positions the menu cursor and its decoration at the selected cell in a nine-column page. */
void position_menu_grid_entries(ItemMenuPart **parts, s32 cell_index) {
    s32 row_y;
    s32 x_offset;
    s32 column_x;
    ItemMenuPart *decoration;
    ItemMenuPartPosition *position;
    ColorCommand *commands;

    column_x = ((cell_index % NAME_PAGE_CELLS) % NAME_PAGE_COLUMNS) * 11;
    parts[MENU_PART_GRID_MARKER]->position->x = column_x - 43;
    row_y = ((cell_index % NAME_PAGE_CELLS) / NAME_PAGE_COLUMNS) * 16;
    parts[MENU_PART_GRID_MARKER]->position->y = row_y + 15;
    decoration = parts[MENU_PART_GRID_OUTLINE];
    commands = (ColorCommand *)decoration->handler;
    x_offset = (commands->width >> 1) - 41;
    position = decoration->position;
    position->x = column_x + x_offset;
    commands = (ColorCommand *)parts[MENU_PART_GRID_OUTLINE]->handler;
    parts[MENU_PART_GRID_OUTLINE]->position->y = row_y + ((commands->height >> 1) + 15);
}

/* Creates a copy of the chosen name entry character page; returns zero if it cannot be allocated. */
char *create_name_entry_character_page(s32 page_index, s32 page_start) {
    char *buffer;

    buffer = alloc_node_body(NAME_PAGE_BUFFER_BYTES);
    if (buffer != NULL) {
        buffer = copy_indexed_menu_string(buffer, page_index, page_start, NAME_PAGE_CELLS);
    }
    return buffer;
}

/* Counts matching entry values in the 64-record menu list, stopping at the first zero value. */
s32 count_menu_entry_matches(s32 target_type) {
    s32 index;
    s32 count;
    u8 record_type;

    count = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        record_type = GAME_STATE->text_records[index].type;
        if (record_type == 0) {
            break;
        }
        if (record_type == target_type) {
            count++;
        }
    }
    return count;
}

/* Counts matching value pairs in the menu list, stopping at the first zero entry value. */
s32 count_menu_entry_pair_matches(s32 target_type, s32 target_subtype) {
    s32 index;
    s32 count;
    u8 record_type;

    count = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        record_type = GAME_STATE->text_records[index].type;
        if (record_type == 0) {
            break;
        }
        if ((record_type == target_type) && (GAME_STATE->text_records[index].subtype == target_subtype)) {
            count++;
        }
    }
    return count;
}

/* Returns the index of the requested occurrence of a value among 64 menu entries, or -1. */
s32 find_menu_entry_occurrence(s32 target_type, s32 target_occurrence) {
    s32 occurrence;
    s32 index;

    occurrence = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        if (GAME_STATE->text_records[index].type == target_type) {
            if (occurrence == target_occurrence) {
                return index;
            }
            occurrence++;
        }
    }
    return -1;
}

/* Returns the index of the first of the 64 text records, from start_index on, that has the given type, or -1. */
s32 find_menu_entry_from_index(s32 target_type, s32 start_index) {
    s32 index;

    for (index = start_index; index < TEXT_RECORD_COUNT; index++) {
        if (GAME_STATE->text_records[index].type == target_type) {
            return index;
        }
    }
    return -1;
}

/* Returns the requested occurrence of a value pair among 64 menu entries, or -1. */
s32 find_menu_entry_pair_occurrence(s32 target_type, s32 target_subtype, s32 target_occurrence) {
    s32 occurrence;
    s32 index;

    occurrence = 0;
    index = occurrence;

    do {
        if (GAME_STATE->text_records[index].type == target_type &&
            GAME_STATE->text_records[index].subtype == target_subtype) {
            if (occurrence == target_occurrence) {
                return index;
            }
            occurrence++;
        }
        index++;
    } while (index < TEXT_RECORD_COUNT);
    return -1;
}

/*
 * Returns the index of the first of the 64 text records, from start_index on, with the given type and subtype, or -1.
 */
s32 find_menu_entry_by_pair_from_index(s32 target_type, s32 target_subtype, s32 start_index) {
    s32 i;
    for (i = start_index; i < TEXT_RECORD_COUNT; i++) {
        if (GAME_STATE->text_records[i].type == target_type &&
            GAME_STATE->text_records[i].subtype == target_subtype) {
            return i;
        }
    }
    return -1;
}

/* Allocates a page buffer and copies the names of up to eight matching menu entries into its 18-byte slots. */
char *pack_selected_menu_entries(s32 target_type, s32 position, s32 entry_count) {
    char *buffer;
    s32 entry;
    s32 i;

    position /= NAME_PAGE_CELLS;
    buffer = alloc_node_body(NAME_PAGE_BUFFER_BYTES);
    if (buffer != NULL) {
        entry_count -= position * NAME_PAGE_ROWS;
        if (entry_count > NAME_PAGE_ROWS) {
            entry_count = NAME_PAGE_ROWS;
        }
        entry = find_menu_entry_occurrence(target_type, position * NAME_PAGE_ROWS);
        for (i = 0; i < entry_count; i++) {
            strncpy(buffer + i * NAME_PAGE_ROW_BYTES, GAME_STATE->text_records[entry].text, TEXT_RECORD_COPY_BYTES);
            entry = find_menu_entry_from_index(target_type, entry + 1);
        }
    }
    return buffer;
}
/* Byte strides in the species and name dimensions of name_entry_preset_names. */
enum FamiliarPresetLayout {
    FAMILIAR_PRESET_NAME_BYTES = 0xD, /* Advance to the next preset name within a species row */
    FAMILIAR_PRESET_SPECIES_BYTES = 0x41, /* Advance past all preset names for a species */
};

/* Use the same preset names for both of Kewne's species numbers. */
/* Use the same preset names for both of Kewne's species numbers. */
void *get_name_entry_preset_name(s32 row_id, s32 entry_index) {
    s32 row;

    row = MONSTER_KEWNE;
    if (row_id != MONSTER_KEWNE_FIRST_VISIT) {
        row = row_id;
    }
    return name_entry_preset_names + (row * FAMILIAR_PRESET_SPECIES_BYTES) + (entry_index * FAMILIAR_PRESET_NAME_BYTES);
}

/* Builds the page of eight names at a scroll position: on the first page five preset names
 * come first, then matching records. */
char *build_menu_text_page(s32 target_type, s32 position, s32 entry_count, s32 target_subtype) {
    char *buffer;
    s32 entry;
    s32 slot;

    position /= NAME_PAGE_CELLS;
    buffer = alloc_node_body(NAME_PAGE_BUFFER_BYTES);
    if (buffer != NULL) {
        entry_count -= position * NAME_PAGE_ROWS;
        if (entry_count > NAME_PAGE_ROWS) {
            entry_count = NAME_PAGE_ROWS;
        }
        if (position == 0) {
            for (slot = 0; slot < FAMILIAR_PRESET_COUNT; slot++) {
                strncpy(buffer + slot * NAME_PAGE_ROW_BYTES,
                        get_name_entry_preset_name(target_subtype, slot + position * NAME_PAGE_ROWS),
                        NAME_PAGE_ROW_BYTES);
            }
            entry = find_menu_entry_pair_occurrence(target_type, target_subtype, 0);
            for (; slot < entry_count; slot++) {
                strncpy(buffer + slot * NAME_PAGE_ROW_BYTES, GAME_STATE->text_records[entry].text,
                        TEXT_RECORD_COPY_BYTES);
                entry = find_menu_entry_by_pair_from_index(target_type, target_subtype, entry + 1);
            }
        } else {
            entry = find_menu_entry_pair_occurrence(target_type, target_subtype,
                                                    position * NAME_PAGE_ROWS - FAMILIAR_PRESET_COUNT);
            for (slot = 0; slot < entry_count; slot++) {
                strncpy(buffer + slot * NAME_PAGE_ROW_BYTES, GAME_STATE->text_records[entry].text,
                        TEXT_RECORD_COPY_BYTES);
                entry = find_menu_entry_by_pair_from_index(target_type, target_subtype, entry + 1);
            }
        }
    }
    return buffer;
}

/*
 * Replaces the panel's character page: drops the old text, stores half the page's length as the count, loads the new
 * text and returns the panel.
 */
void *reload_name_entry_character_page(MenuPanelResource *resource, s32 page_start) {
    flag_object_for_removal(resource->page_text);
    resource->count = get_indexed_string_half_length(resource->kind);
    resource->page_text = create_name_entry_character_page(resource->kind, page_start);
    return resource;
}

/* Retire the old name entry page text and pack its replacement using the count of matching entries. Return the updated
 * record.
 */
void *reload_name_entry_record_page(MenuPanelResource *resource, s32 page_start) {
    s32 entry_count;

    flag_object_for_removal(resource->page_text);
    entry_count = count_menu_entry_matches(resource->kind);
    resource->count = entry_count;
    resource->page_text = pack_selected_menu_entries(resource->kind, page_start, entry_count);
    return resource;
}

/* Retire the old page text and count matching records plus five presets.
 * Rebuild the requested page and return the same panel resource. */
void *refresh_menu_derived_value(MenuPanelResource *resource, s32 page_start, s32 target_subtype) {
    s32 entry_count;

    flag_object_for_removal(resource->page_text);
    entry_count = count_menu_entry_pair_matches(resource->kind, target_subtype) + FAMILIAR_PRESET_COUNT;
    resource->count = entry_count;
    resource->page_text = build_menu_text_page(resource->kind, page_start, entry_count, target_subtype);
    return resource;
}

/* MenuProgressState.page_mode selects the page loader and input callbacks. */
enum NameMenuMode {
    NAME_MENU_CHARACTERS = 0, /* Load a character page and let the player move between individual cells */
    NAME_MENU_RECORDS = 1, /* Load saved or preset names and let the player select a row */
};

/* Reloads the character page in mode zero. Other modes reload the record page, except that kind 0x13 rebuilds the
 * derived text page. */
void reload_name_entry_page(MenuPanelResource *resource, s32 mode, s32 page_start, s32 target_subtype) {
    if (mode == NAME_MENU_CHARACTERS) {
        reload_name_entry_character_page(resource, page_start);
        return;
    }
    if (resource->kind != ITEM_KIND_FAMILIAR) {
        reload_name_entry_record_page(resource, page_start);
        return;
    }
    refresh_menu_derived_value(resource, page_start, target_subtype);
}

/* Restarts the menu countdown at the saved limit and schedules the parent's item window handler. Disables the menu
 * and hides its grid cursor and decoration. */
void reset_menu_countdown_object(MenuProgressState *progress) {
    NODE_HEADER(progress)->update_callback = tick_menu_countdown;
    progress->transition_step = progress->transition_steps;
    schedule_item_view_window_callback(progress->parent);
    disable_menu_and_hide_grid_cursor(NODE_HEADER(progress));
}

/* Handles grid movement with button repeat, selection and cancel actions, and page changes. */
void handle_menu_grid_input(MenuProgressState *menu) {
    GameWork *input;
    s32 index_step = 0;
    s32 repeat_ticks;
    s32 next_index;
    s32 selected_index;
    s32 item_count;
    s32 remaining_items;

    input = &g_game_work;
    if (input->controller.held == 0)
        return;
    if (input->controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        reset_menu_countdown_object(menu);
        return;
    }
    if (input->controller.pressed & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        select_item_view_final_action(menu->parent);
        return;
    }
    if (input->controller.pressed & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reload_name_entry_page(&menu->resource, menu->page_mode,
                               (menu->cell_index / NAME_PAGE_CELLS) * NAME_PAGE_CELLS, menu->record_subtype);
        write_text_and_advance_selection(get_item_view_selection_child(menu->parent),
                                         menu->resource.page_text +
                                             ((menu->cell_index % NAME_PAGE_CELLS) * TEXT_CELL_BYTES));
        if (menu->page_mode == NAME_MENU_RECORDS ||
            is_text_editor_cursor_at_start(menu->parent_body->children[ITEM_VIEW_SELECTION]) != 0) {
            reset_menu_countdown_object(menu);
            select_item_view_final_action(menu->parent);
        }
        return;
    }

    if (input->controller.held & PAD_DIRECTIONS) {
        if (input->controller.pressed & PAD_DIRECTIONS) {
            menu->repeat_ticks = 0;
            if (input->controller.pressed & PAD_LEFT) {
                index_step = -1;
            } else if (input->controller.pressed & PAD_RIGHT) {
                index_step = 1;
            } else if (input->controller.pressed & PAD_UP) {
                index_step = -NAME_PAGE_COLUMNS;
            } else if (input->controller.pressed & PAD_DOWN) {
                index_step = NAME_PAGE_COLUMNS;
            }
        } else {
            repeat_ticks = menu->repeat_ticks;
            if (repeat_ticks >= 9) {
                menu->repeat_ticks = repeat_ticks - 1;
                if (input->controller.held & PAD_LEFT) {
                    index_step = -1;
                } else if (input->controller.held & PAD_RIGHT) {
                    index_step = 1;
                } else if (input->controller.held & PAD_UP) {
                    index_step = -NAME_PAGE_COLUMNS;
                } else if (input->controller.held & PAD_DOWN) {
                    index_step = NAME_PAGE_COLUMNS;
                }
            } else {
                menu->repeat_ticks = repeat_ticks + 1;
            }
        }
    }

    if (index_step == 0)
        return;
    SD_Call(AUDIO_CURSOR_MOVE);
    selected_index = menu->cell_index;
    item_count = menu->resource.count;
    next_index = selected_index + index_step;
    remaining_items = item_count - next_index;
    if (remaining_items <= 0 || item_count < remaining_items)
        return;
    menu->cell_index = next_index;
    if ((next_index - index_step) / NAME_PAGE_CELLS == next_index / NAME_PAGE_CELLS) {
        position_menu_grid_entries(menu->entries, next_index);
        return;
    }
    hide_grid_cursor_and_decoration(menu->entries);
    NODE_HEADER(menu)->update_callback = update_menu_page_switch;
    menu->transition_step = menu->transition_steps;
}

/* Handles vertical menu movement with button repeat, text selection, and close or cancel actions. */
void handle_menu_button_input(MenuProgressState *menu) {
    GameWork *input = &g_game_work;
    s32 cursor_step = 0;
    s32 repeat_count;
    s32 new_offset;
    s32 old_offset;
    s32 row_count;
    s32 rows_left;

    if (input->controller.held == 0) {
        return;
    }

    if (input->controller.pressed & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        NODE_HEADER(menu)->update_callback = tick_menu_countdown;
        menu->transition_step = menu->transition_steps;
        disable_menu_and_hide_grid_cursor(NODE_HEADER(menu));
        schedule_item_view_window_callback(menu->parent);
        return;
    }

    if (input->controller.pressed & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        select_item_view_final_action(menu->parent);
        return;
    }

    if (input->controller.pressed & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reload_name_entry_page(&menu->resource, menu->page_mode,
                               (menu->cell_index / NAME_PAGE_CELLS) * NAME_PAGE_CELLS,
                               menu->record_subtype);
        copy_string_to_object_buffer(get_item_view_selection_child(menu->parent),
                                     menu->resource.page_text +
                                         (menu->cell_index % NAME_PAGE_CELLS) * TEXT_CELL_BYTES);
        return;
    }

    if (input->controller.held & (PAD_UP | PAD_DOWN)) {
        if (input->controller.pressed & (PAD_UP | PAD_DOWN)) {
            menu->repeat_ticks = 0;
            if (input->controller.pressed & PAD_UP) {
                cursor_step = -NAME_PAGE_COLUMNS;
            } else if (input->controller.pressed & PAD_DOWN) {
                cursor_step = NAME_PAGE_COLUMNS;
            }
        } else {
            repeat_count = menu->repeat_ticks;
            if (repeat_count >= 9) {
                menu->repeat_ticks = repeat_count - 1;
                if (input->controller.held & PAD_UP) {
                    cursor_step = -NAME_PAGE_COLUMNS;
                } else if (input->controller.held & PAD_DOWN) {
                    cursor_step = NAME_PAGE_COLUMNS;
                }
            } else {
                menu->repeat_ticks = repeat_count + 1;
            }
        }
    }

    if (cursor_step == 0) {
        return;
    }

    SD_Call(AUDIO_CURSOR_MOVE);
    new_offset = menu->cell_index + cursor_step;
    row_count = menu->resource.count;
    rows_left = row_count - new_offset / NAME_PAGE_COLUMNS;
    if (rows_left <= 0 || row_count < rows_left) {
        return;
    }

    old_offset = new_offset - cursor_step;
    menu->cell_index = new_offset;
    if (new_offset / NAME_PAGE_CELLS != old_offset / NAME_PAGE_CELLS) {
        hide_grid_cursor_and_decoration(menu->entries);
        NODE_HEADER(menu)->update_callback = update_menu_page_switch;
        menu->transition_step = menu->transition_steps;
        return;
    }

    position_menu_grid_entries(menu->entries, new_offset);
}

/* Dispatches the enabled menu callback for this mode. */
void invoke_enabled_menu_callback(MenuProgressState *progress) {
    if (progress->enabled != 0) {
        menu_enabled_callbacks[progress->page_mode](progress);
    }
}

/* Calls invoke_enabled_menu_callback with record. */
void update_enabled_menu_callback(MenuProgressState *progress) { invoke_enabled_menu_callback(progress); }

/* Steps the cursor's frame stream, hands over to update_enabled_menu_callback unless the step returns 0, and runs the
 * enabled menu callback.
 */
void update_enabled_menu_stream(MenuProgressState *progress) {
    if (advance_timed_tagged_stream(&progress->cursor) != 0) {
        NODE_HEADER(progress)->update_callback = update_enabled_menu_callback;
        progress->transition_step = 0;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Copies the rectangle template and sets its height to current times 144 divided by maximum plus
 * four, then draws it with shared_primitive_color.
 */
void draw_menu_progress_bar(MenuProgressState *progress, s32 current, s32 maximum) {
    RECT rect = { -56, 8, 120, 0 };

    rect.h = (current * 0x90 / maximum) + 4;
    build_tinted_gradient_rect(progress->commands->bar.slots,
                               &rect, &shared_primitive_color);
}

/* Sets the y position of the menu's ratio label to numerator * 144 / denominator. */
void store_scaled_menu_ratio(ItemMenuPart **parts, s32 numerator, s32 denominator) {
    parts[MENU_PART_RATIO_LABEL]->position->y =
        numerator * 0x90 / denominator;
}

/* Positions eight menu row objects using a shared scaled vertical offset and 16-pixel spacing. */
void position_scaled_entries(ItemMenuPart **parts, s32 scale_numerator, s32 scale_denominator) {
    s32 scaled_y;
    s32 entry_index;
    s32 scaled_numerator;
    s32 entry_offset;
    ItemMenuPart **object_entry;
    ItemMenuPart *object;

    entry_index = MENU_PART_ROWS;
    scaled_numerator = scale_numerator * 144;
    entry_offset = -144;
    object_entry = &parts[MENU_PART_ROWS];
    while (entry_index < MENU_PART_BOTTOM_ROW) {
        scaled_y = scaled_numerator / scale_denominator;
        object = *object_entry++;
        entry_index++;
        object->position->y =
            scaled_y + entry_offset + 144;
        entry_offset += 16;
    }
}

/* Loads row text resources as their objects enter the display range and retires them when they leave. */
void refresh_menu_entry_resources(ItemMenuPart **parts, char *page_text) {
    char name[0x20];
    s32 name_offset;
    s32 entry_index;
    ItemMenuPart **entry_slot;

    entry_index = MENU_PART_ROWS;
    entry_slot = &parts[MENU_PART_ROWS];
    name_offset = 0;
    for (;;) {
        ItemMenuPart *entry = *entry_slot;
        ItemMenuPartPosition *position = entry->position;
        s32 row_y = position->y;
        memcpy(name, menu_entry_name_prefix, sizeof(menu_entry_name_prefix));

        if (row_y >= 121) {
            if (entry->handler == NULL) {
                strncat(name, page_text + name_offset, NAME_PAGE_ROW_BYTES);
                (*entry_slot)->handler = create_label_glyph_entries(name, GLYPH_LABEL_STYLE);
            }
        } else if (entry->handler != NULL) {
            flag_optional_object_for_removal(entry->handler);
            (*entry_slot)->handler = NULL;
        }
        entry_slot += 1;
        entry_index += 1;
        name_offset += NAME_PAGE_ROW_BYTES;
        if (entry_index >= MENU_PART_BOTTOM_ROW) {
            break;
        }
    }
}

/*
 * Updates the scaled ratio, progress bar, entry positions, and named resources from the object
 * values, then advances its tagged stream.
 */
void update_menu_rows_and_progress_bar(MenuProgressState *progress) {
    store_scaled_menu_ratio(progress->entries, progress->transition_step, progress->transition_steps);
    draw_menu_progress_bar(progress, progress->transition_step, progress->transition_steps);
    position_scaled_entries(progress->entries, progress->transition_step, progress->transition_steps);
    refresh_menu_entry_resources(progress->entries, progress->resource.page_text);
    advance_timed_tagged_stream(&progress->cursor);
}

/*
 * Updates the scaled ratio, progress bar, entry positions, and named resources from
 * transition_step/transition_steps, then advances the tagged stream.
 */
void update_menu_progress_bar(MenuProgressState *progress) {
    store_scaled_menu_ratio(progress->entries, progress->transition_step, progress->transition_steps);
    draw_menu_progress_bar(progress, progress->transition_step, progress->transition_steps);
    position_scaled_entries(progress->entries, progress->transition_step, progress->transition_steps);
    refresh_menu_entry_resources(progress->entries, progress->resource.page_text);
    advance_timed_tagged_stream(&progress->cursor);
}

/*
 * Runs the menu's mode update and counts up; past the limit, puts back the cursor marker and grid positions and goes
 * on to update_enabled_menu_stream.
 */
void update_menu_list_opening(MenuProgressState *progress) {
    menu_update_callbacks[progress->page_mode](progress);
    progress->transition_step++;
    if (progress->transition_steps < progress->transition_step) {
        show_grid_cursor_and_decoration(progress->entries, &progress->commands->lines[0].command);
        position_menu_grid_entries(progress->entries, progress->cell_index);
        NODE_HEADER(progress)->update_callback = update_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Runs the menu's mode countdown and counts down; below zero, holds the count at 0 and goes on to
 * update_enabled_menu_stream.
 */
void tick_menu_countdown(MenuProgressState *progress) {
    menu_countdown_callbacks[progress->page_mode](progress);
    progress->transition_step--;
    if (progress->transition_step < 0) {
        progress->transition_step = 0;
        NODE_HEADER(progress)->update_callback = update_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(progress);
}

/* Counts a page change of the menu down, then shows the page of 72 cells that holds the selection and goes back to
 * normal updates.
 */
void update_menu_page_switch(MenuProgressState *progress) {
    menu_page_countdown_callbacks[progress->page_mode](progress);
    progress->transition_step--;
    if (progress->transition_step < 0) {
        progress->transition_step = 0;
        reload_name_entry_page(&progress->resource, progress->page_mode,
                               (progress->cell_index / NAME_PAGE_CELLS) * NAME_PAGE_CELLS, progress->record_subtype);
        NODE_HEADER(progress)->update_callback = update_menu_list_opening;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Turns the menu into view, taking its Y rotation from a quarter turn to 0, then switches to
 * update_enabled_menu_callback.
 */
void update_menu_opening_rotation(MenuProgressState *progress) {
    progress->display_binding.position->position.rotation_y =
        (ANGLE_QUARTER_TURN - ((progress->transition_step << 10) / progress->transition_steps));
    progress->transition_step++;
    if (progress->transition_steps < progress->transition_step) {
        progress->transition_step = 0;
        NODE_HEADER(progress)->update_callback = update_enabled_menu_callback;
    }
    invoke_enabled_menu_callback(progress);
}

/* Links the panel parts in the context draw order (menu_context_chain_indices) and returns the chain head. */
ItemMenuPart *link_menu_record_nodes(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, menu_context_chain_indices, MENU_PART_COUNT);
}

/* Links the panel parts in the entry draw order (menu_entry_chain_indices) and returns the chain head. */
ItemMenuPart *build_menu_entry_chain(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, menu_entry_chain_indices, MENU_PART_COUNT);
}

/*
 * Copies the two-line template. In mode one it sets both line positions and widths before
 * returning the command list.
 */
void *init_menu_record_for_mode(MenuProgressCommands *commands, s32 mode) {
    copy_menu_record_template(commands->lines);
    if (mode == NAME_MENU_RECORDS) {
        commands->lines[0].command.x = -49;
        commands->lines[1].command.x = -49;
        commands->lines[0].command.width = 99;
        commands->lines[1].command.width = 99;
    }
    return commands;
}

/* Copies default header records, links their buffers, and sets menu position and display fields. */
void init_menu_header_records(MenuProgressState *unused, ItemMenuDisplayLinks *header,
                              MenuDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *block_defaults = &display_block_defaults;
    DisplayPositionWords *vector_defaults = &display_vector_defaults;
    s32 *first_word;

    block->words[0] = block_defaults->words[0];
    first_word = &vector_defaults->rotation_xy;
    block->words[1] = block_defaults->words[1];
    block->words[2] = block_defaults->words[2];
    block->words[3] = block_defaults->words[3];

    position->words.rotation_xy = *first_word;
    position->words.rotation_z_offset_x = vector_defaults->rotation_z_offset_x;
    position->words.offset_yz = vector_defaults->offset_yz;

    header->display = &block->fields;
    header->position = position;
    header->draw_commands = NULL;

    header->display->x = -88;
    header->display->y = -64;
    header->display->depth = 512;
    header->position->position.rotation_y = ANGLE_QUARTER_TURN;
    header->position->position.offset_x = -80;
    header->display->order = MENU_DISPLAY_ORDER_DEFAULT;
}

/* Assigns panel widgets, initializes the progress bar, and positions eight text rows. */
void init_menu_panel_rows(MenuProgressState *panel, ItemMenuPart **parts) {
    s16 row_y;
    s16 row_x;
    s32 slot_index;
    ItemMenuPart **widget_slot;
    ItemMenuPartPosition *widget_data;

    parts[MENU_PART_PRIMARY_LABEL]->handler = menu_panel_primary_label_commands;
    parts[MENU_PART_RATIO_LABEL]->handler = menu_panel_ratio_indicator_commands;
    init_scaled_entry_cursor(&panel->cursor, &name_list_cursor_template, &parts[MENU_PART_CURSOR]->handler);
    parts[MENU_PART_GRID_MARKER]->handler = NULL;
    parts[MENU_PART_GRID_OUTLINE]->handler = NULL;
    parts[MENU_PART_GRID_OUTLINE]->position->x = 88;
    parts[MENU_PART_PROGRESS_BAR]->handler =
        &panel->commands->bar;
    draw_menu_progress_bar(panel, 0, 1);
    slot_index = MENU_PART_ROWS;
    row_x = 88;
    row_y = 144;
    widget_slot = &parts[MENU_PART_ROWS];
    while (slot_index < MENU_PART_BOTTOM_ROW) {
        (*widget_slot)->handler = NULL;
        (*widget_slot)->position->x = row_x;
        slot_index += 1;
        widget_data = (*widget_slot)->position;
        widget_slot++;
        widget_data->y = row_y;
        row_y += 16;
    }
    parts[MENU_PART_BOTTOM_ROW]->position->x = 76;
    parts[MENU_PART_BOTTOM_ROW]->handler = NULL;
}

/* Saves the parent node, its body and the initial resource kind. Starts the menu's opening rotation at step zero
 * with a limit of four. */
void start_menu_opening_rotation(MenuProgressState *progress, ObjectNodeHeader *parent, s32 resource_kind) {
    progress->parent = parent;
    progress->parent_body = NODE_BODY(parent);
    progress->transition_steps = 4;
    progress->initial_resource_kind = resource_kind;
    progress->transition_step = 0;
    NODE_HEADER(progress)->update_callback = update_menu_opening_rotation;
}

/* Sets up the menu's opening turn, its display records and its panel rows.
 */
void init_name_list_panel(MenuProgressState *panel, ObjectNodeHeader *parent, s32 initial_resource_kind) {
    start_menu_opening_rotation(panel, parent, initial_resource_kind);
    init_menu_header_records(panel, &panel->display_binding,
                             &panel->display_block, &panel->header_position);
    init_menu_panel_rows(panel, panel->entries);
}

/* Allocates menu entries and their shared data buffer, returning 1 when both allocations succeed. */
s32 alloc_menu_object_buffers(MenuPanelBody *panel, s32 part_count) {
    s32 success = 0;
    MenuProgressState *progress = &panel->progress;
    void **buffers = panel->buffers;
    ItemMenuPart **allocated_parts;

    allocated_parts = rebuild_pointer_pool(buffers, part_count, 8);
    progress->entries = allocated_parts;
    if (allocated_parts != NULL) {
        MenuProgressCommands *commands = append_allocated_node_body(buffers, 8);

        progress->commands = commands;
        if (commands != NULL) {
            progress->display_position.words.rotation_xy = display_vector_defaults.rotation_xy;
            progress->display_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            progress->display_position.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(progress->entries, &progress->display_position, MENU_PART_COUNT);
            success = 1;
        }
    }
    return success;
}

/* Open the name entry grid in mode 0 at cell zero and load the first page. Link the entries, clear the row objects
 * and start the opening animation. */
void open_name_entry_grid(ObjectNodeHeader *node, s32 resource_kind) {
    MenuProgressState *progress;

    progress = NODE_BODY(node);
    progress->page_mode = NAME_MENU_CHARACTERS;
    progress->display_binding.position->position.rotation_y = 0;
    progress->resource.kind = resource_kind;
    progress->cell_index = 0;
    reload_name_entry_page(&progress->resource, progress->page_mode, 0, progress->record_subtype);
    init_menu_record_for_mode(progress->commands, progress->page_mode);
    progress->display_binding.next = link_menu_record_nodes(progress->entries);
    clear_menu_value_objects(progress->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(progress)->update_callback = update_menu_list_opening;
}

/* Open the mode 1 list at cell zero using the parent's item index. Load the page, link its entries, clear the row
 * objects and start the opening animation. */
void open_menu_list_for_parent_item(ObjectNodeHeader *node) {
    MenuProgressState *progress;

    progress = NODE_BODY(node);
    progress->page_mode = NAME_MENU_RECORDS;
    progress->display_binding.position->position.rotation_y = 0;
    progress->cell_index = 0;
    progress->record_subtype = progress->parent_body->item_index;
    progress->resource.kind = progress->initial_resource_kind;
    reload_name_entry_page(&progress->resource, progress->page_mode, 0,
                           progress->record_subtype);
    init_menu_record_for_mode(progress->commands, progress->page_mode);
    progress->display_binding.next = link_menu_record_nodes(progress->entries);
    clear_menu_value_objects(progress->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(progress)->update_callback = update_menu_list_opening;
}

/* Allocates a menu child and its buffers, initializes its data and drawing, and retires failed
   allocations. */
ObjectNodeHeader *create_menu_child_object(ObjectNodeHeader *parent, s32 initial_resource_kind) {
    ObjectNodeHeader *obj;
    MenuPanelBody *panel;

    obj = alloc_flagged_object_node(0);
    if (obj != NULL) {
        panel = NODE_BODY(obj);
        if (alloc_menu_object_buffers(panel, MENU_PART_COUNT) != 0) {
            obj->sprite = (struct SpriteFrameState *)&panel->progress.display_binding;
            panel->progress.display_binding.next = build_menu_entry_chain(panel->progress.entries);
            init_name_list_panel(&panel->progress, parent, initial_resource_kind);
            register_node(obj, draw_tinted_node_sprites_scratch);
            disable_menu_and_hide_grid_cursor(obj);
        } else {
            release_null_terminated_entries(panel->buffers);
            obj->flags |= NODE_REMOVE;
            obj = NULL;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return obj;
}

/* Marks the eight row resources and final widget resource for removal, clearing the row pointers. */
void clear_menu_value_objects(ItemMenuPart **parts) {
    ItemMenuPart **value_slot;
    s32 slot_index;

    slot_index = MENU_PART_ROWS;
    value_slot = &parts[MENU_PART_ROWS];
    while (slot_index < MENU_PART_BOTTOM_ROW) {
        slot_index += 1;
        flag_optional_object_for_removal((*value_slot)->handler);
        (*value_slot)->handler = NULL;
        value_slot += 1;
    }
    flag_optional_object_for_removal(parts[MENU_PART_BOTTOM_ROW]->handler);
}

/* Retires the menu's rows and names, releases its buffers, and marks the menu itself for removal. */
void retire_menu_object(ObjectNodeHeader *header) {
    MenuPanelBody *body;
    u16 objectFlags;
    s32 globalFlags;

    if (header != NULL) {
        body = NODE_BODY(header);
        clear_menu_value_objects(body->progress.entries);
        flag_object_for_removal(body->progress.resource.page_text);
        release_null_terminated_entries(body->buffers);
        objectFlags = header->flags;
        globalFlags = object_flag_block.flags;
        header->flags = objectFlags | NODE_REMOVE;
        object_flag_block.flags = globalFlags | OBJECT_REMOVE_PENDING;
    }
}

/* Disable the menu and hide both the grid cursor and its decoration. */
void disable_menu_and_hide_grid_cursor(ObjectNodeHeader *node) {
    MenuProgressState *progress;

    progress = NODE_BODY(node);
    progress->enabled = 0;
    hide_grid_cursor_and_decoration(progress->entries);
}

/* Sets the menu ready flag to one. */
void mark_menu_object_ready(ObjectNodeHeader *node) {
    MenuProgressState *progress = NODE_BODY(node);
    progress->enabled = 1;
}

/* Writes four line commands that frame a rectangle, a dark pair and a mirrored light pair; returns the last command. */
ColorCommand *build_menu_draw_packets(ColorCommand *packet, RECT *bounds) {
    u32 packet_flags;

    packet->color = menu_line_dark_color;
    packet->code = GPU_LINE_F3;
    packet->x = bounds->x;
    packet->y = bounds->y;
    packet->width = bounds->w;
    packet->height = bounds->h;

    packet++;

    packet->color = menu_line_dark_color;
    packet->code = GPU_LINE_F3;
    packet->x = bounds->x;
    packet->y = bounds->y;
    packet->width = bounds->w + 1;
    packet->height = bounds->h + 1;

    packet++;

    packet->color = menu_line_light_color;
    packet->code = GPU_LINE_F3;
    packet->x = bounds->x;
    packet->y = bounds->y;
    packet->width = bounds->w;
    packet->height = bounds->h;
    packet_flags = DISPLAY_MIRROR_X | DISPLAY_MIRROR_Y;
    packet->flags = packet_flags;

    packet++;

    packet->color = menu_line_light_color;
    packet->code = GPU_LINE_F3;
    packet->x = bounds->x;
    packet->y = bounds->y;
    packet->width = bounds->w + 1;
    packet->height = bounds->h + 1;
    packet->flags = packet_flags;
    return packet;
}

/* Copies the two line commands and returns their destination. */
PackedMenuLine *copy_menu_record_template(PackedMenuLine *dest) {
    dest[0] = menu_record_template.lines[0];
    dest[1] = menu_record_template.lines[1];
    return dest;
}
