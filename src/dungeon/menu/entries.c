/* Paged menu records, cursor input, widget setup, resource lifetime, and drawing packets. */
#include "sdk/libc.h"
#include "engine/graphics.h"
#include "engine/item.h"
#include "shared/audio_commands.h"
#include "dungeon/system.h"
#include "shared/object_node.h"
#include "dungeon/menu.h"
#include "dungeon/menu/entries.h"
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


/* Hide the grid cursor and its decoration. */
void hide_grid_cursor_and_decoration(ItemMenuPart **parts) {
    parts[MENU_PART_GRID_MARKER]->handler = 0;
    parts[MENU_PART_GRID_OUTLINE]->handler = 0;
}

/* Restore the cursor marker and the row's command list. */
void show_grid_cursor_and_decoration(ItemMenuPart **parts, ColorCommand *commands) {
    parts[MENU_PART_GRID_MARKER]->handler = menu_cursor_marker_widget_resource;
    parts[MENU_PART_GRID_OUTLINE]->handler = commands;
}

/* Positions the menu cursor and its decoration at the selected cell in a nine-column page. */
void position_menu_grid_entries(ItemMenuPart **parts, s32 cell_index) {
    s32 row_y;
    s32 x_offset;
    s32 column_x;
    ItemMenuPart *decoration;
    ItemMenuPartPosition *position;
    ColorCommand *commands;

    column_x = ((cell_index % 72) % 9) * 0xB;
    parts[MENU_PART_GRID_MARKER]->position->x = column_x - 0x2B;
    row_y = ((cell_index % 72) / 9) * 0x10;
    parts[MENU_PART_GRID_MARKER]->position->y = row_y + 0xF;
    decoration = parts[MENU_PART_GRID_OUTLINE];
    commands = (ColorCommand *)decoration->handler;
    x_offset = (commands->width >> 1) - 0x29;
    position = decoration->position;
    position->x = column_x + x_offset;
    commands = (ColorCommand *)parts[MENU_PART_GRID_OUTLINE]->handler;
    parts[MENU_PART_GRID_OUTLINE]->position->y = row_y + ((commands->height >> 1) + 0xF);
}

/* Creates a copy of the chosen name entry character page; returns zero if it cannot be allocated. */
char *allocate_name_entry_character_page(s32 setup_value, s32 setup_data) {
    char *resource;

    resource = allocate_node_body(0x91);
    if (resource != 0) {
        resource = copy_indexed_menu_string(resource, setup_value, setup_data, 0x48);
    }
    return resource;
}

/* Counts matching entry values in the 64-record menu list, stopping at the first zero value. */
s32 count_menu_entry_matches(s32 target_value) {
    s32 index;
    s32 count;
    u8 value;

    count = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        value = GAME_STATE->text_records[index].type;
        if (value == 0) {
            break;
        }
        if (value == target_value) {
            count++;
        }
    }
    return count;
}

/* Counts matching value pairs in the menu list, stopping at the first zero entry value. */
s32 count_menu_entry_pair_matches(s32 target_value, s32 prefix_value) {
    s32 index;
    s32 count;
    u8 value;

    count = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        value = GAME_STATE->text_records[index].type;
        if (value == 0) {
            break;
        }
        if ((value == target_value) && (GAME_STATE->text_records[index].subtype == prefix_value)) {
            count++;
        }
    }
    return count;
}

/* Returns the index of the requested occurrence of a value among 64 menu entries, or -1. */
s32 find_menu_entry_occurrence(s32 target_value, s32 target_occurrence) {
    s32 occurrence;
    s32 index;

    occurrence = 0;
    for (index = 0; index < TEXT_RECORD_COUNT; index++) {
        if (GAME_STATE->text_records[index].type == target_value) {
            if (occurrence == target_occurrence) {
                return index;
            }
            occurrence++;
        }
    }
    return -1;
}

/* Returns the index of the first of the 64 text records, from start_index on, that has the given type, or -1. */
s32 find_menu_entry_from_index(s32 target_value, s32 start_index)
{
    s32 index;

    for (index = start_index; index < TEXT_RECORD_COUNT; index++) {
        if (GAME_STATE->text_records[index].type == target_value) {
            return index;
        }
    }
    return -1;
}

/* Returns the requested occurrence of a value pair among 64 menu entries, or -1. */
s32 find_menu_entry_pair_occurrence(s32 target_value, s32 prefix_value, s32 target_occurrence)
{
    s32 occurrence;
    s32 index;

    occurrence = 0;
    index = occurrence;

    do {
        if (GAME_STATE->text_records[index].type == target_value &&
            GAME_STATE->text_records[index].subtype == prefix_value) {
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
s32 find_menu_entry_by_pair_from_index(s32 match_byte_2, s32 match_byte_1, s32 start_index)
{
    s32 i;
    for (i = start_index; i < TEXT_RECORD_COUNT; i++) {
        if (GAME_STATE->text_records[i].type == match_byte_2 &&
            GAME_STATE->text_records[i].subtype == match_byte_1) {
            return i;
        }
    }
    return -1;
}

/* Allocates a page buffer and copies the names of up to eight matching menu entries into its 18-byte slots. */
char *pack_selected_menu_entries(s32 held_entry_set, s32 position, s32 entry_count) {
    char *buffer;
    s32 entry;
    s32 i;

    position /= 72;
    buffer = allocate_node_body(0x91);
    if (buffer != NULL) {
        entry_count -= position * 8;
        if (entry_count > 8) {
            entry_count = 8;
        }
        entry = find_menu_entry_occurrence(held_entry_set, position * 8);
        for (i = 0; i < entry_count; i++) {
            strncpy(buffer + i * 0x12, GAME_STATE->text_records[entry].text, 0x12);
            entry = find_menu_entry_from_index(held_entry_set, entry + 1);
        }
    }
    return buffer;
}
void *get_name_entry_preset_name(s32 row_id, s32 entry_index)
{
    s32 row;

    row = MONSTER_KEWNE;
    if (row_id != MONSTER_KEWNE_FIRST_VISIT) {
        row = row_id;
    }
    return name_entry_preset_names + (row * 0x41) + (entry_index * 0xD);
}

/* Builds the page of eight names at a scroll position: five preset names come first, then the matching records. */
char *build_menu_text_page(s32 context, s32 position, s32 entry_count, s32 list_type) {
    char *buffer;
    s32 entry;
    s32 slot;

    position /= 72;
    buffer = allocate_node_body(0x91);
    if (buffer != NULL) {
        entry_count -= position * 8;
        if (entry_count > 8) {
            entry_count = 8;
        }
        if (position == 0) {
            for (slot = 0; slot < 5; slot++) {
                strncpy(buffer + slot * 0x12, get_name_entry_preset_name(list_type, slot + position * 8), 0x12);
            }
            entry = find_menu_entry_pair_occurrence(context, list_type, 0);
            for (; slot < entry_count; slot++) {
                strncpy(buffer + slot * 0x12, GAME_STATE->text_records[entry].text, 0x12);
                entry = find_menu_entry_by_pair_from_index(context, list_type, entry + 1);
            }
        } else {
            entry = find_menu_entry_pair_occurrence(context, list_type, position * 8 - 5);
            for (slot = 0; slot < entry_count; slot++) {
                strncpy(buffer + slot * 0x12, GAME_STATE->text_records[entry].text, 0x12);
                entry = find_menu_entry_by_pair_from_index(context, list_type, entry + 1);
            }
        }
    }
    return buffer;
}

/*
 * Replaces the panel's character page: drops the old text, stores half the page's length as the count, loads the new
 * text and returns the panel.
 */
void *reload_name_entry_character_page(MenuPanelResource *resource, s32 resource_arg) {
    flag_object_for_removal(resource->page_text);
    resource->count = get_indexed_string_half_length(resource->kind);
    resource->page_text = allocate_name_entry_character_page(resource->kind, resource_arg);
    return resource;
}

/*
 * Flags the old resource for removal, counts matching entries, and packs a replacement resource
 * using that count; returns the record.
 */
void *reload_name_entry_record_page(MenuPanelResource *resource, s32 resource_arg) {
    s32 resource_value;

    flag_object_for_removal(resource->page_text);
    resource_value = count_menu_entry_matches(resource->kind);
    resource->count = resource_value;
    resource->page_text = pack_selected_menu_entries(resource->kind, resource_arg, resource_value);
    return resource;
}

/*
 * Flags the old resource for removal and rebuilds its text page with a pair-match count plus five;
 * returns the state.
 */
void *refresh_menu_derived_value(MenuTextPageState *resource, s32 replacementInput, s32 calculationInput) {
    s32 adjustedValue;

    flag_object_for_removal(resource->text_page);
    adjustedValue = count_menu_entry_pair_matches(resource->record_type, calculationInput) + 5;
    resource->entry_count = adjustedValue;
    resource->text_page = build_menu_text_page(resource->record_type, replacementInput, adjustedValue, calculationInput);
    return resource;
}

/*
 * Refreshes the record resource in mode zero; other modes rebuild the entry resource, using the
 * derived text page for state 0x13.
 */
void reload_name_entry_page(s32 *resource, s32 mode, s32 page_start, s32 extra_value)
{
    if (mode == 0) {
        reload_name_entry_character_page(resource, page_start);
        return;
    }
    if (*resource != 0x13) {
        reload_name_entry_record_page(resource, page_start);
        return;
    }
    refresh_menu_derived_value(resource, page_start, extra_value);
}

/*
 * Installs the countdown callback with the saved count, restores default object data, and clears
 * the embedded menu state.
 */
void reset_menu_countdown_object(MenuProgressState *progress) {
    NODE_HEADER(progress)->update_callback = tick_menu_countdown;
    progress->transition_step = progress->transition_steps;
    schedule_item_view_window_callback(progress->parent);
    disable_menu_and_hide_grid_cursor(NODE_HEADER(progress));
}

/* Handles grid movement with button repeat, selection and cancel actions, and page changes. */
void handle_menu_grid_input(MenuProgressState *menu) {
    GameWork *input;
    s32 held_buttons;
    s32 pressed_buttons;
    s32 index_step = 0;
    s32 repeat_ticks;
    s32 next_index;
    s32 selected_index;
    s32 item_count;
    s32 remaining_items;
    s32 repeat_buttons;

    input = &g_game_work;
    held_buttons = input->buttons;
    if (held_buttons == 0)
        return;
    pressed_buttons = input->pressed_buttons;
    if (pressed_buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        reset_menu_countdown_object(menu);
        return;
    }
    if (pressed_buttons & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        select_item_view_final_action(menu->parent);
        return;
    }
    if (pressed_buttons & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reload_name_entry_page(&menu->resource.kind, menu->page_mode,
                      (menu->cell_index / 72) * 72, menu->record_subtype);
        write_text_and_advance_selection(get_item_view_selection_child(menu->parent),
                      menu->resource.page_text + ((menu->cell_index % 72) * 2));
        if (menu->page_mode == 1 ||
            is_text_editor_cursor_at_start(menu->parent_body->children[ITEM_VIEW_SELECTION]) != 0) {
            reset_menu_countdown_object(menu);
            select_item_view_final_action(menu->parent);
        }
        return;
    }

    if (held_buttons & PAD_DIRECTIONS) {
        if (pressed_buttons & PAD_DIRECTIONS) {
            menu->repeat_ticks = 0;
            pressed_buttons = input->pressed_buttons;
            if (pressed_buttons & PAD_LEFT) {
                index_step = -1;
            } else if (pressed_buttons & PAD_RIGHT) {
                index_step = 1;
            } else if (pressed_buttons & PAD_UP) {
                index_step = -9;
            } else if (pressed_buttons & PAD_DOWN) {
                index_step = 9;
            }
        } else {
            repeat_ticks = menu->repeat_ticks;
            if (repeat_ticks >= 9) {
                menu->repeat_ticks = repeat_ticks - 1;
                repeat_buttons = input->buttons;
                if (repeat_buttons & PAD_LEFT) {
                    index_step = -1;
                } else if (repeat_buttons & PAD_RIGHT) {
                    index_step = 1;
                } else if (repeat_buttons & PAD_UP) {
                    index_step = -9;
                } else if (repeat_buttons & PAD_DOWN) {
                    index_step = 9;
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
    if (!(remaining_items > 0 && item_count >= remaining_items))
        return;
    menu->cell_index = next_index;
    if ((next_index - index_step) / 72 == next_index / 72) {
        position_menu_grid_entries(menu->entries, next_index);
        return;
    }
    hide_grid_cursor_and_decoration(menu->entries);
    NODE_HEADER(menu)->update_callback = advance_menu_page_switch;
    menu->transition_step = menu->transition_steps;

}

/* Handles vertical menu movement with button repeat, text selection, and close or cancel actions. */
void handle_menu_button_input(MenuProgressState *menu) {
    GameWork *input = &g_game_work;
    s32 held_buttons;
    s32 buttons;
    s32 cursor_step = 0;
    s32 repeat_count;
    s32 new_offset;
    s32 old_offset;
    s32 row_count;
    s32 rows_left;

    held_buttons = input->buttons;
    if (held_buttons == 0) {
        return;
    }

    buttons = input->pressed_buttons;
    if (buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        NODE_HEADER(menu)->update_callback = tick_menu_countdown;
        menu->transition_step = menu->transition_steps;
        disable_menu_and_hide_grid_cursor(NODE_HEADER(menu));
        schedule_item_view_window_callback(menu->parent);
        return;
    }

    if (buttons & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        select_item_view_final_action(menu->parent);
        return;
    }

    if (buttons & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reload_name_entry_page(&menu->resource.kind, menu->page_mode,
                      (menu->cell_index / 72) * 72,
                      menu->record_subtype);
        copy_string_to_object_buffer(get_item_view_selection_child(menu->parent),
                      menu->resource.page_text +
                      (menu->cell_index % 72) * 2);
        return;
    }

    if (held_buttons & (PAD_UP | PAD_DOWN)) {
        if (buttons & (PAD_UP | PAD_DOWN)) {
            menu->repeat_ticks = 0;
            buttons = input->pressed_buttons;
            if (buttons & PAD_UP) {
                cursor_step = -9;
            } else if (buttons & PAD_DOWN) {
                cursor_step = 9;
            }
        } else {
            repeat_count = menu->repeat_ticks;
            if (repeat_count >= 9) {
                menu->repeat_ticks = repeat_count - 1;
                buttons = input->buttons;
                if (buttons & PAD_UP) {
                    cursor_step = -9;
                } else if (buttons & PAD_DOWN) {
                    cursor_step = 9;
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
    rows_left = row_count - new_offset / 9;
    if (rows_left <= 0 || row_count < rows_left) {
        return;
    }

    old_offset = new_offset - cursor_step;
    menu->cell_index = new_offset;
    if (new_offset / 72 != old_offset / 72) {
        hide_grid_cursor_and_decoration(menu->entries);
        NODE_HEADER(menu)->update_callback = advance_menu_page_switch;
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

/*
 * Advances the tagged stream and switches to the enabled callback updater with count zero on
 * completion, then invokes the enabled menu callback.
 */
void advance_enabled_menu_stream(MenuProgressState *progress) {
    if (advance_timed_tagged_stream(&progress->cursor) != 0) {
        NODE_HEADER(progress)->update_callback = update_enabled_menu_callback;
        progress->transition_step = 0;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Copies the rectangle template and sets its height to current times 0x90 divided by maximum plus
 * four, then draws it with shared_primitive_color.
 */
void draw_menu_progress_bar(MenuProgressState *progress, s32 current, s32 maximum) {
    RECT rect = { -56, 8, 120, 0 };

    rect.h = (current * 0x90 / maximum) + 4;
    build_tinted_gradient_rect(progress->commands->bar.slots,
                               &rect, &shared_primitive_color);
}

/* Sets the y position of the menu's ratio label to numerator * 0x90 / denominator. */
void store_scaled_menu_ratio(ItemMenuPart **parts, s32 numerator, s32 denominator) {
    parts[MENU_PART_RATIO_LABEL]->position->y =
        numerator * 0x90 / denominator;
}

/* Positions eight menu row objects using a shared scaled vertical offset and 16-pixel spacing. */
void position_scaled_entries(ItemMenuPart **parts, s32 scale_numerator, s32 scale_denominator) {
    s32 scaled_value;
    s32 entry_index;
    s32 scaled_numerator;
    s32 entry_offset;
    ItemMenuPart **object_entry;
    ItemMenuPart *object;

    entry_index = 6;
    scaled_numerator = scale_numerator * 0x90;
    entry_offset = -0x90;
    object_entry = &parts[MENU_PART_ROWS];
    while (entry_index < MENU_PART_BOTTOM_ROW) {
        scaled_value = scaled_numerator / scale_denominator;
        object = *object_entry++;
        entry_index++;
        object->position->y =
            scaled_value + entry_offset + 0x90;
        entry_offset += 0x10;
    }
}

/* Loads row text resources as their objects enter the display range and retires them when they leave. */
void refresh_menu_entry_resources(ItemMenuPart **parts, char *resource_names)
{
    char name[0x20];
    s32 name_offset;
    s32 entry_index;
    ItemMenuPart **entry_slot;

    entry_index = 6;
    entry_slot = &parts[MENU_PART_ROWS];
    name_offset = 0;
    for (;;) {
        ItemMenuPart *entry = *entry_slot;
        ItemMenuPartPosition *position = entry->position;
        s32 row_y = position->y;
        memcpy(name, menu_entry_name_prefix, sizeof(menu_entry_name_prefix));

        if (row_y >= 0x79) {
            if (entry->handler == 0) {
                strncat(name, resource_names + name_offset, 0x12);
                (*entry_slot)->handler = func_8004DC14(name, 1);
            }
        } else if (entry->handler != 0) {
            flag_optional_object_for_removal(entry->handler);
            (*entry_slot)->handler = 0;
        }
        entry_slot += 1;
        entry_index += 1;
        name_offset += 0x12;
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
 * on to advance_enabled_menu_stream.
 */
void advance_menu_list_opening(MenuProgressState *progress) {
    menu_update_callbacks[progress->page_mode](progress);
    progress->transition_step++;
    if (progress->transition_steps < progress->transition_step) {
        show_grid_cursor_and_decoration(progress->entries, &progress->commands->lines[0].command);
        position_menu_grid_entries(progress->entries, progress->cell_index);
        NODE_HEADER(progress)->update_callback = advance_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Runs the menu's mode countdown and counts down; below zero, holds the count at 0 and goes on to
 * advance_enabled_menu_stream.
 */
void tick_menu_countdown(MenuProgressState *progress) {
    menu_countdown_callbacks[progress->page_mode](progress);
    progress->transition_step--;
    if (progress->transition_step < 0) {
        progress->transition_step = 0;
        NODE_HEADER(progress)->update_callback = advance_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Runs the page countdown callback and, once the count is negative, refreshes state using a value
 * rounded to a multiple of 72 and installs the update callback. Invokes the enabled callback each
 * update.
 */
void advance_menu_page_switch(MenuProgressState *progress) {
    menu_page_countdown_callbacks[progress->page_mode](progress);
    progress->transition_step--;
    if (progress->transition_step < 0) {
        progress->transition_step = 0;
        reload_name_entry_page(&progress->resource.kind, progress->page_mode, (progress->cell_index / 72) * 72, progress->record_subtype);
        NODE_HEADER(progress)->update_callback = advance_menu_list_opening;
    }
    invoke_enabled_menu_callback(progress);
}

/*
 * Turns the menu into view, taking its Y rotation from a quarter turn to 0, then switches to
 * update_enabled_menu_callback.
 */
void advance_menu_opening_rotation(MenuProgressState *progress) {
    progress->display_binding.position->position.rotation_y =
        (0x400 - ((progress->transition_step << 0xA) / progress->transition_steps));
    progress->transition_step++;
    if (progress->transition_steps < progress->transition_step) {
        progress->transition_step = 0;
        NODE_HEADER(progress)->update_callback = update_enabled_menu_callback;
    }
    invoke_enabled_menu_callback(progress);
}

/* Links the panel parts in the context draw order (menu_context_chain_indices) and returns the chain head. */
ItemMenuPart *link_menu_record_nodes(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, &menu_context_chain_indices, MENU_PART_COUNT);
}

/* Links the panel parts in the entry draw order (menu_entry_chain_indices) and returns the chain head. */
ItemMenuPart *build_menu_entry_chain(ItemMenuPart **parts) { return build_reverse_indexed_chain(parts, menu_entry_chain_indices, MENU_PART_COUNT); }

/*
 * Copies the two-line template. In mode one it sets both line positions and widths before
 * returning the command list.
 */
void *initialize_menu_record_for_mode(MenuProgressCommands *commands, s32 mode) {
    copy_menu_record_template(commands->lines);
    if (mode == 1) {
        commands->lines[0].command.x = -0x31;
        commands->lines[1].command.x = -0x31;
        commands->lines[0].command.width = 0x63;
        commands->lines[1].command.width = 0x63;
    }
    return commands;
}

/* Copies default header records, links their buffers, and sets menu position and display fields. */
void initialize_menu_header_records(MenuProgressState *unused, ItemMenuDisplayLinks *header,
                                    StorageDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *defaults_a = &display_block_defaults;
    DisplayPositionWords *defaults_b = &display_vector_defaults;
    s32 *first_word;

    block->words[0] = defaults_a->words[0];
    first_word = &defaults_b->rotation_xy;
    block->words[1] = defaults_a->words[1];
    block->words[2] = defaults_a->words[2];
    block->words[3] = defaults_a->words[3];

    position->words.rotation_xy = *first_word;
    position->words.rotation_z_offset_x = defaults_b->rotation_z_offset_x;
    position->words.offset_yz = defaults_b->offset_yz;

    header->display = &block->display;
    header->position = position;
    header->draw_commands = 0;

    header->display->x = -0x58;
    header->display->y = -0x40;
    header->display->depth = 0x200;
    header->position->position.rotation_y = 0x400;
    header->position->position.offset_x = -0x50;
    header->display->order = 4;
}

/* Assigns panel widgets, initializes the progress bar, and positions eight text rows. */
void initialize_menu_panel_rows(MenuProgressState *panel, ItemMenuPart **parts) {
    s16 row_y;
    s16 row_x;
    s32 slot_index;
    ItemMenuPart **widget_slot;
    ItemMenuPartPosition *widget_data;

    parts[MENU_PART_PRIMARY_LABEL]->handler = menu_panel_primary_label_commands;
    parts[MENU_PART_RATIO_LABEL]->handler = menu_panel_ratio_indicator_commands;
    initialize_scaled_entry_cursor(&panel->cursor, &name_list_cursor_template, &parts[MENU_PART_CURSOR]->handler);
    parts[MENU_PART_GRID_MARKER]->handler = 0;
    parts[MENU_PART_GRID_OUTLINE]->handler = 0;
    parts[MENU_PART_GRID_OUTLINE]->position->x = 0x58;
    parts[MENU_PART_PROGRESS_BAR]->handler =
        &panel->commands->bar;
    draw_menu_progress_bar(panel, 0, 1);
    slot_index = 6;
    row_x = 0x58;
    row_y = 0x90;
    widget_slot = &parts[MENU_PART_ROWS];
    while (slot_index < MENU_PART_BOTTOM_ROW) {
        (*widget_slot)->handler = 0;
        (*widget_slot)->position->x = row_x;
        slot_index += 1;
        widget_data = (*widget_slot)->position;
        widget_slot++;
        widget_data->y = row_y;
        row_y += 0x10;
    }
    parts[MENU_PART_BOTTOM_ROW]->position->x = 0x4C;
    parts[MENU_PART_BOTTOM_ROW]->handler = 0;
}

/*
 * Stores the parent node and body, sets the fade limit and clears the count. Installs the
 * value-fade callback.
 */
void start_menu_opening_rotation(MenuProgressState *progress, ObjectNodeHeader *parent, s32 resource_kind) {
    progress->parent = parent;
    progress->parent_body = NODE_BODY(parent);
    progress->transition_steps = 4;
    progress->initial_resource_kind = resource_kind;
    progress->transition_step = 0;
    NODE_HEADER(progress)->update_callback = advance_menu_opening_rotation;
}

/*
 * Initializes the range and fade state, binds the three embedded header records, and initializes
 * panel rows through the linked entry pointer.
 */
void initialize_name_list_panel(MenuProgressState *panel, ObjectNodeHeader *parent, s32 initial_resource_kind) {
    start_menu_opening_rotation(panel, parent, initial_resource_kind);
    initialize_menu_header_records(panel, &panel->display_binding,
        &panel->display_block, &panel->header_position);
    initialize_menu_panel_rows(panel, panel->entries);
}

/* Allocates menu entries and their shared data buffer, returning 1 when both allocations succeed. */
s32 allocate_menu_object_buffers(MenuPanelBody *panel, s32 buffer_param)
{
    s32 success = 0;
    MenuProgressState *progress = &panel->progress;
    void **buffers = panel->buffers;
    ItemMenuPart **allocated_parts;

    allocated_parts = rebuild_pointer_pool(buffers, buffer_param, 8);
    progress->entries = allocated_parts;
    if (allocated_parts != 0) {
        MenuProgressCommands *commands = append_allocated_node_body(buffers, 8);

        progress->commands = commands;
        if (commands != 0) {
            progress->display_position.words.rotation_xy = display_vector_defaults.rotation_xy;
            progress->display_position.words.rotation_z_offset_x = display_vector_defaults.rotation_z_offset_x;
            progress->display_position.words.offset_yz = display_vector_defaults.offset_yz;
            set_menu_part_vectors(progress->entries, &progress->display_position, MENU_PART_COUNT);
            success = 1;
        }
    }
    return success;
}

/* Resets menu selection, builds its entry links, clears row resources, and installs the update callback. */
void open_name_entry_grid(ObjectNodeHeader *node, s32 initial_value) {
    MenuProgressState *state;

    state = NODE_BODY(node);
    state->page_mode = 0;
    state->display_binding.position->position.rotation_y = 0;
    state->resource.kind = initial_value;
    state->cell_index = 0;
    reload_name_entry_page(&state->resource.kind, state->page_mode, 0, state->record_subtype);
    initialize_menu_record_for_mode(state->commands, state->page_mode);
    state->linked_parts = link_menu_record_nodes(state->entries);
    clear_menu_value_objects(state->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(state)->update_callback = advance_menu_list_opening;
}

/* Initializes menu mode 1, builds its entry links, clears row resources, and installs the update callback. */
void open_menu_list_for_parent_item(ObjectNodeHeader *node) {
    MenuProgressState *object_state;

    object_state = NODE_BODY(node);
    object_state->page_mode = 1;
    object_state->display_binding.position->position.rotation_y = 0;
    object_state->cell_index = 0;
    object_state->record_subtype = object_state->parent_body->item_index;
    object_state->resource.kind = object_state->initial_resource_kind;
    reload_name_entry_page(&object_state->resource.kind, object_state->page_mode, 0,
        object_state->record_subtype);
    initialize_menu_record_for_mode(object_state->commands, object_state->page_mode);
    object_state->linked_parts = link_menu_record_nodes(object_state->entries);
    clear_menu_value_objects(object_state->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(object_state)->update_callback = advance_menu_list_opening;
}

/* Allocates a menu child and its buffers, initializes its data and drawing, and retires failed
   allocations. */
void *create_menu_child_object(ObjectNodeHeader *parent, s32 descriptor_value)
{
    ObjectNodeHeader *obj;
    MenuPanelBody *sub;

    obj = allocate_flagged_object_node(0);
    if (obj != 0) {
        sub = NODE_BODY(obj);
        if (allocate_menu_object_buffers(sub, MENU_PART_COUNT) != 0) {
            obj->sprite = (struct SpriteFrameState *)&sub->progress.display_binding;
            sub->progress.linked_parts = build_menu_entry_chain(sub->progress.entries);
            initialize_name_list_panel(&sub->progress, parent, descriptor_value);
            register_node(obj, draw_tinted_node_sprites_scratch);
            disable_menu_and_hide_grid_cursor(obj);
        } else {
            release_null_terminated_entries(sub->buffers);
            obj->flags |= NODE_REMOVE;
            obj = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return obj;
}

/* Marks the eight row resources and final widget resource for removal, clearing the row pointers. */
void clear_menu_value_objects(ItemMenuPart **parts) {
    ItemMenuPart **value_slot;
    s32 slot_index;

    slot_index = 6;
    value_slot = &parts[MENU_PART_ROWS];
    while (slot_index < MENU_PART_BOTTOM_ROW) {
        slot_index += 1;
        flag_optional_object_for_removal((*value_slot)->handler);
        (*value_slot)->handler = 0;
        value_slot += 1;
    }
    flag_optional_object_for_removal(parts[MENU_PART_BOTTOM_ROW]->handler);
}

/* Retires the menu's rows and names, releases its buffers, and marks the menu itself for removal. */
void retire_menu_object(ObjectNodeHeader *header)
{
    MenuPanelBody *body;
    u16 objectFlags;
    s32 globalFlags;

    if (header != 0) {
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

/* Clear the panel state and hide its cursor and decoration. */
void disable_menu_and_hide_grid_cursor(ObjectNodeHeader *node) {
    MenuProgressState *state;

    state = NODE_BODY(node);
    state->enabled = 0;
    hide_grid_cursor_and_decoration(state->entries);
}

/* Sets the menu ready flag to one. */
void mark_menu_object_ready(ObjectNodeHeader *node) {
    MenuProgressState *state = NODE_BODY(node);
    state->enabled = 1;
}

/* Writes four line commands that frame a rectangle, a dark pair and a mirrored light pair; returns the last command. */
ColorCommand *build_menu_draw_packets(ColorCommand *packet, RECT *bounds) {
    u32 packet_type;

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
    packet_type = DISPLAY_MIRROR_X | DISPLAY_MIRROR_Y;
    packet->flags = packet_type;

    packet++;

    packet->color = menu_line_light_color;
    packet->code = GPU_LINE_F3;
    packet->x = bounds->x;
    packet->y = bounds->y;
    packet->width = bounds->w + 1;
    packet->height = bounds->h + 1;
    packet->flags = packet_type;
    return packet;
}

/* Copies the two line commands and returns their destination. */
PackedMenuLine *copy_menu_record_template(PackedMenuLine *dest) {
    dest[0] = menu_record_template.lines[0];
    dest[1] = menu_record_template.lines[1];
    return dest;
}
