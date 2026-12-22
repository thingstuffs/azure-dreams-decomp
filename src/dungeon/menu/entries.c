/* Paged menu records, cursor input, widget setup, resource lifetime, and drawing packets. */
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
#include "shared/item_menu.h"


/* Hide the grid cursor and its decoration. */
void clear_menu_state_values(ItemMenuPart **parts) {
    parts[MENU_PART_AUXILIARY_LABEL]->handler = 0;
    parts[MENU_PART_TOP_ROW]->handler = 0;
}

/* Restore the cursor marker and the row's command list. */
void set_entry_destination_and_value(ItemMenuPart **parts, ColorCommand *commands) {
    parts[MENU_PART_AUXILIARY_LABEL]->handler = menu_cursor_marker_widget_resource;
    parts[MENU_PART_TOP_ROW]->handler = commands;
}

/* Positions the menu cursor and its decoration at the selected cell in a nine-column page. */
void position_menu_grid_entries(ItemMenuPart **parts, s32 cell_index) {
    s32 row_y;
    s32 x_offset;
    s32 column_x;
    ItemMenuPart *decoration;
    ItemMenuPartPosition *position;
    ItemMenuPart *decoration_row;
    ColorCommand *commands;

    column_x = ((cell_index % 72) % 9) * 0xB;
    parts[MENU_PART_AUXILIARY_LABEL]->position->x = (s16)(column_x - 0x2B);
    row_y = ((cell_index % 72) / 9) * 0x10;
    parts[MENU_PART_AUXILIARY_LABEL]->position->y = (s16)(row_y + 0xF);
    decoration = parts[MENU_PART_TOP_ROW];
    commands = (ColorCommand *)decoration->handler;
    x_offset = commands->width;
    position = decoration->position;
    x_offset = (u32)x_offset >> 1;
    x_offset -= 0x29;
    position->x = (s16)(column_x + x_offset);
    /* BYTES: Reload the decoration into a separate local for the vertical position. */
    decoration_row = parts[MENU_PART_TOP_ROW];
    commands = (ColorCommand *)decoration_row->handler;
    decoration_row->position->y = (s16)(row_y + ((commands->height >> 1) + 0xF));
}

/*
 * Creates callback resource 0x91 and, on success, configures it with the supplied data and size
 * 0x48; returns zero on creation failure.
 */
char *configure_menu_resource(s32 setup_value, s32 setup_data) {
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
    for (index = 0; index < 0x40; index++) {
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
    for (index = 0; index < 0x40; index++) {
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
    for (index = 0; index < 0x40; index++) {
        if (GAME_STATE->text_records[index].type == target_value) {
            if (occurrence == target_occurrence) {
                return index;
            }
            occurrence++;
        }
    }
    return -1;
}

/*
 * Searches 19-byte records from the starting index through slot 63 for a matching field at offset
 * 0x57D2, returning the index or -1.
 */
s32 find_menu_entry_from_index(s32 target_value, s32 start_index)
{
    s32 index;

    for (index = start_index; index < 0x40; index++) {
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
    } while (index < 0x40);
    return -1;
}

/*
 * Searches 19-byte records from the starting index through slot 63 for both matching bytes at
 * offsets 0x57D1 and 0x57D2, returning the index or -1.
 */
s32 find_menu_entry_by_pair_from_index(s32 match_byte_2, s32 match_byte_1, s32 start_index)
{
    s32 i;
    for (i = start_index; i < 0x40; i++) {
        if (GAME_STATE->text_records[i].type == match_byte_2 &&
            GAME_STATE->text_records[i].subtype == match_byte_1) {
            return i;
        }
    }
    return -1;
}

/* Allocates a page buffer and copies up to eight matching 18-byte menu records into it. */
s32 pack_selected_menu_entries(s32 held_entry_set, s32 position, s32 entry_count) {
    s32 start_entry;
    s32 buffer;
    s32 entry_index;
    s32 copied_count;
    register s32 write_ptr;
    s32 copy_count;
    TextRecord *entries;

    entry_index = position;
    entry_index /= 72;
    copy_count = entry_count;
    buffer = allocate_node_body(0x91);
    if (buffer != 0) {
        start_entry = entry_index << 3;
        copy_count -= start_entry;
        if (copy_count >= 9) {
            copy_count = 8;
        }
        entry_index = find_menu_entry_occurrence(held_entry_set, start_entry);
        copied_count = 0;
        if (copy_count > 0) {
            entries = GAME_STATE->text_records;
            write_ptr = buffer;
            do {
                strncpy(write_ptr,
                        (u8 *)((u32)(entry_index * 0x13) + (unsigned long)entries), 0x12);
                entry_index = find_menu_entry_from_index(held_entry_set, entry_index + 1);
                copied_count += 1;
                write_ptr += 0x12;
            } while (copied_count < copy_count);
        }
    }
    copied_count = buffer;
    return copied_count;
}

void *get_mapped_menu_table_entry(s32 row_id, s32 entry_index)
{
    s32 row;

    row = 2;
    if (row_id != 0x39) {
        row = row_id;
    }
    return name_entry_preset_names + (row * 0x41) + (entry_index * 0xD);
}

/* Builds a page of matching menu records, including five fixed entries on the first page. */
s32 build_menu_text_page(s32 context, s32 scroll_y, s32 entry_count, s32 list_type) {
    s32 slot;
    s32 dest;
    s32 entry_type;
    s32 text_table;
    s32 buffer;

    entry_type = list_type;
    scroll_y /= 72;
    buffer = allocate_node_body(0x91);
    if (buffer != 0) {
        entry_count -= scroll_y * 8;
        if (entry_count >= 9) {
            entry_count = 8;
        }
        if (scroll_y == 0) {
            slot = 0;
            dest = slot;
            scroll_y = buffer;
            do {
                func_80069E88(scroll_y, get_mapped_menu_table_entry(entry_type, slot | dest), 0x12);
                slot += 1;
                scroll_y += 0x12;
            } while (slot < 5);
            scroll_y = find_menu_entry_pair_occurrence(context, entry_type, 0);
            if (slot < entry_count) {
                text_table = (s32)0x800157C0;
                dest = (slot * 0x12) + buffer;
                do {
                    func_80069E88(dest, (scroll_y * 0x13) + text_table, 0x12);
                    scroll_y = find_menu_entry_by_pair_from_index(context, entry_type, scroll_y + 1);
                    slot += 1;
                    dest += 0x12;
                } while (slot < entry_count);
                return buffer;
            }
        } else {
            scroll_y = find_menu_entry_pair_occurrence(context, entry_type, (scroll_y * 8) - 5);
            slot = 0;
            if (entry_count > 0) {
                text_table = (s32)0x800157C0;
                dest = buffer;
                do {
                    func_80069E88(dest, (scroll_y * 0x13) + text_table, 0x12);
                    scroll_y = find_menu_entry_by_pair_from_index(context, entry_type, scroll_y + 1);
                    slot += 1;
                    dest += 0x12;
                } while (slot < entry_count);
            }
        }
    }
    return buffer;
}

/*
 * Flags the old resource for removal, refreshes the stored half-byte length, and creates a
 * replacement resource; returns the record.
 */
void *refresh_menu_record_resource(MenuPanelResource *record, s32 resource_arg) {
    flag_object_for_removal(record->names);
    record->count = get_indexed_string_half_length(record->kind);
    record->names = configure_menu_resource(record->kind, resource_arg);
    return record;
}

/*
 * Flags the old resource for removal, counts matching entries, and packs a replacement resource
 * using that count; returns the record.
 */
void *rebuild_menu_resource(MenuPanelResource *record, s32 resource_arg) {
    s32 resource_value;

    flag_object_for_removal(record->names);
    resource_value = count_menu_entry_matches(record->kind);
    record->count = resource_value;
    record->names = pack_selected_menu_entries(record->kind, resource_arg, resource_value);
    return record;
}

/*
 * Flags the old resource for removal and rebuilds its text page with a pair-match count plus five;
 * returns the state.
 */
void *refresh_menu_derived_value(ovl_1831cd8_818123E4_S_800273E4_0 *state, s32 replacementInput, s32 calculationInput) {
    s32 adjustedValue;

    flag_object_for_removal(state->unk_08);
    adjustedValue = count_menu_entry_pair_matches(state->unk_00, calculationInput) + 5;
    state->unk_04 = adjustedValue;
    state->unk_08 = build_menu_text_page(state->unk_00, replacementInput, adjustedValue, calculationInput);
    return state;
}

/*
 * Refreshes the record resource in mode zero; other modes rebuild the entry resource, using the
 * derived text page for state 0x13.
 */
void dispatch_menu_state_update(s32 *state, s32 mode, s32 value, s32 extra_value)
{
    if (mode == 0) {
        refresh_menu_record_resource(state, value);
        return;
    }
    if (*state != 0x13) {
        rebuild_menu_resource(state, value);
        return;
    }
    refresh_menu_derived_value(state, value, extra_value);
}

/*
 * Installs the countdown callback with the saved count, restores default object data, and clears
 * the embedded menu state.
 */
void reset_menu_countdown_object(MenuProgressState *progress) {
    NODE_HEADER(progress)->update_callback = tick_menu_countdown;
    progress->current = progress->maximum;
    reset_object_to_default_data(progress->parent);
    clear_menu_embedded_state(NODE_HEADER(progress));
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
    pressed_buttons = (input->pressed_buttons);
    if (pressed_buttons & PAD_CIRCLE) {
        SD_Call(AUDIO_CANCEL);
        reset_menu_countdown_object(menu);
        return;
    }
    if (pressed_buttons & PAD_TRIANGLE) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        set_item_state_from_object(menu->parent);
        return;
    }
    if (pressed_buttons & PAD_CROSS) {
        SD_Call(AUDIO_MENU_CONFIRM);
        dispatch_menu_state_update(&menu->resource.kind, menu->mode,
                      (menu->cell_index / 72) * 72, menu->resource_argument);
        write_text_and_advance_selection(get_second_work_value(menu->parent),
                      menu->resource.names + ((menu->cell_index % 72) * 2));
        if (menu->mode == 1 ||
            has_available_object(menu->parent_body->children[ITEM_VIEW_SELECTION]) != 0) {
            reset_menu_countdown_object(menu);
            set_item_state_from_object(menu->parent);
        }
        return;
    }

    if (held_buttons & PAD_DIRECTIONS) {
        if (pressed_buttons & PAD_DIRECTIONS) {
            menu->repeat_ticks = 0;
            pressed_buttons = (input->pressed_buttons);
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
    clear_menu_state_values(menu->entries);
    NODE_HEADER(menu)->update_callback = run_menu_countdown_callback;
    menu->current = menu->maximum;

    return;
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

    buttons = (input->pressed_buttons);
    if (buttons & 0x20) {
        SD_Call(AUDIO_CANCEL);
        NODE_HEADER(menu)->update_callback = tick_menu_countdown;
        menu->current = menu->maximum;
        clear_menu_embedded_state(NODE_HEADER(menu));
        reset_object_to_default_data(menu->parent);
        return;
    }

    if (buttons & 0x10) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        set_item_state_from_object(menu->parent);
        return;
    }

    if (buttons & 0x40) {
        SD_Call(AUDIO_MENU_CONFIRM);
        dispatch_menu_state_update(&menu->resource.kind, menu->mode,
                      (menu->cell_index / 72) * 72,
                      menu->resource_argument);
        copy_string_to_object_buffer(get_second_work_value(menu->parent),
                      menu->resource.names +
                      (menu->cell_index % 72) * 2);
        return;
    }

    if (held_buttons & (PAD_UP | PAD_DOWN)) {
        if (buttons & 0x5000) {
            menu->repeat_ticks = 0;
            buttons = (input->pressed_buttons);
            if (buttons & 0x1000) {
                cursor_step = -9;
            } else if (buttons & 0x4000) {
                cursor_step = 9;
            }
        } else {
            repeat_count = menu->repeat_ticks;
            if (repeat_count >= 9) {
                menu->repeat_ticks = repeat_count - 1;
                buttons = input->buttons;
                if (buttons & 0x1000) {
                    cursor_step = -9;
                } else if (buttons & 0x4000) {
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
        clear_menu_state_values(menu->entries);
        NODE_HEADER(menu)->update_callback = run_menu_countdown_callback;
        menu->current = menu->maximum;
        return;
    }

    position_menu_grid_entries(menu->entries, new_offset);
}

/* Dispatches the enabled menu callback for this mode. */
void invoke_enabled_menu_callback(MenuProgressState *record) {
    if (record->enabled != 0) {
        menu_enabled_callbacks[record->mode](record);
    }
}

/* Calls invoke_enabled_menu_callback with record. */
void update_enabled_menu_callback(MenuProgressState *record) { invoke_enabled_menu_callback(record); }

/*
 * Advances the tagged stream and switches to the enabled callback updater with count zero on
 * completion, then invokes the enabled menu callback.
 */
void advance_enabled_menu_stream(MenuProgressState *record) {
    if (advance_timed_tagged_stream(&record->cursor) != 0) {
        NODE_HEADER(record)->update_callback = update_enabled_menu_callback;
        record->current = 0;
    }
    invoke_enabled_menu_callback(record);
}

/*
 * Copies the rectangle template and sets its height to current times 0x90 divided by maximum plus
 * four, then draws it with shared_primitive_color.
 */
void draw_menu_progress_bar(MenuProgressState *state, s32 current, s32 maximum) {
    RECT rect;

    rect = menu_progress_bar_rect[0];
    rect.h = ((s32) (current * 0x90) / maximum) + 4;
    build_tinted_gradient_rect(&state->commands->bar.top.command,
                               &rect, &shared_primitive_color);
}

/*
 * Writes the ratio numerator times 0x90 divided by denominator into the linked entry halfword at
 * offset 0x0A.
 */
void store_scaled_menu_ratio(ItemMenuPart **parts, s32 numerator, s32 denominator) {
    parts[MENU_PART_RATIO_LABEL]->position->y =
        (s16) ((s32) (numerator * 0x90) / denominator);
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
    do {
        scaled_value = scaled_numerator / scale_denominator;
        object = *object_entry++;
        entry_index++;
        object->position->y =
            scaled_value + entry_offset + 0x90;
        entry_offset += 0x10;
    } while (entry_index < 0xE);
}

/* Loads row text resources as their objects enter the display range and retires them when they leave. */
void refresh_menu_entry_resources(ItemMenuPart **parts, char *resource_names)
{
    MenuRowName name_buffer;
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
        name_buffer.prefix = menu_entry_name_prefix;

        if (row_y >= 0x79) {
            if (entry->handler == 0) {
                strncat(&name_buffer, resource_names + name_offset, 0x12);
                (*entry_slot)->handler = func_8004DC14((char *)&name_buffer, 1);
            }
        } else if (entry->handler != 0) {
            flag_optional_object_for_removal(entry->handler);
            (*entry_slot)->handler = 0;
        }
        entry_slot += 1;
        entry_index += 1;
        name_offset += 0x12;
        if (entry_index >= 0xE) {
            break;
        }
    }
}

/*
 * Updates the scaled ratio, progress bar, entry positions, and named resources from the object
 * values, then advances its tagged stream.
 */
void update_menu_object_data(MenuProgressState *object) {
    store_scaled_menu_ratio(object->entries, object->current, object->maximum);
    draw_menu_progress_bar(object, object->current, object->maximum);
    position_scaled_entries(object->entries, object->current, object->maximum);
    refresh_menu_entry_resources(object->entries, object->resource.names);
    advance_timed_tagged_stream(&object->cursor);
}

/*
 * Updates the scaled ratio, progress bar, entry positions, and named resources from
 * current/maximum, then advances the tagged stream.
 */
void update_menu_progress_bar(MenuProgressState *state) {
    store_scaled_menu_ratio(state->entries, state->current, state->maximum);
    draw_menu_progress_bar(state, state->current, state->maximum);
    position_scaled_entries(state->entries, state->current, state->maximum);
    refresh_menu_entry_resources(state->entries, state->resource.names);
    advance_timed_tagged_stream(&state->cursor);
}

/*
 * Runs the indexed update callback and increments the counter; after the limit, restores the entry
 * destination and grid positions and installs the record checker. Invokes the enabled callback
 * each update.
 */
void dispatch_menu_update_callback(MenuProgressState *state) {
    menu_update_callbacks[state->mode](state);
    state->current++;
    if (state->maximum < state->current) {
        set_entry_destination_and_value(state->entries, state->commands->lines);
        position_menu_grid_entries(state->entries, state->cell_index);
        NODE_HEADER(state)->update_callback = advance_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(state);
}

/*
 * Runs the indexed countdown callback and decrements the counter; once negative, clamps it to zero
 * and installs the record checker. Invokes the enabled callback each update.
 */
void tick_menu_countdown(MenuProgressState *state) {
    menu_countdown_callbacks[state->mode](state);
    state->current--;
    if (state->current < 0) {
        state->current = 0;
        NODE_HEADER(state)->update_callback = advance_enabled_menu_stream;
    }
    invoke_enabled_menu_callback(state);
}

/*
 * Runs the page countdown callback and, once the count is negative, refreshes state using a value
 * rounded to a multiple of 72 and installs the update callback. Invokes the enabled callback each
 * update.
 */
void run_menu_countdown_callback(MenuProgressState *state) {
    menu_page_countdown_callbacks[state->mode](state);
    state->current--;
    if (state->current < 0) {
        state->current = 0;
        dispatch_menu_state_update(&state->resource.kind, state->mode, (state->cell_index / 72) * 72, state->resource_argument);
        NODE_HEADER(state)->update_callback = dispatch_menu_update_callback;
    }
    invoke_enabled_menu_callback(state);
}

/*
 * Reduces the linked fade halfword from 0x400 using the counter-to-limit ratio and advances the
 * counter. Switches to the enabled updater and clears the count after the limit.
 */
void advance_menu_value_fade(MenuProgressState *progress) {
    s32 nextStep;

    progress->display_binding.position->position.rotation_y =
        (s16) (0x400 - ((progress->current << 0xA) / progress->maximum));
    nextStep = progress->current + 1;
    progress->current = nextStep;
    if (progress->maximum < nextStep) {
        progress->current = 0;
        NODE_HEADER(progress)->update_callback = update_enabled_menu_callback;
    }
    invoke_enabled_menu_callback(progress);
}

/* Links the panel parts in the context draw order (menu_context_chain_indices) and returns the chain head. */
ItemMenuPart *link_menu_record_nodes(ItemMenuPart **parts) {
    return build_reverse_indexed_chain(parts, &menu_context_chain_indices, 15);
}

/* Links the panel parts in the entry draw order (menu_entry_chain_indices) and returns the chain head. */
ItemMenuPart *build_menu_entry_chain(ItemMenuPart **parts) { return build_reverse_indexed_chain(parts, menu_entry_chain_indices, 15); }

/*
 * Copies the two-line template. In mode one it sets both line positions and widths before
 * returning the command list.
 */
void *initialize_menu_record_for_mode(MenuProgressCommands *object, s32 mode) {
    copy_menu_record_template((PackedMenuLine *)object->lines);
    if (mode == 1) {
        object->lines[0].x = -0x31;
        object->lines[1].x = -0x31;
        object->lines[0].width = 0x63;
        object->lines[1].width = 0x63;
    }
    return object;
}

/* Copies default header records, links their buffers, and sets menu position and display fields. */
void initialize_menu_header_records(MenuProgressState *unused, ItemMenuDisplayLinks *header,
                                    StorageDisplayBlock *block, ItemMenuDisplayPosition *position) {
    MenuDisplayBlock *defaults_a = &display_block_defaults;
    DisplayPositionWords *defaults_b = &display_vector_defaults;
    s32 *first_word;

    block->words[0] = defaults_a->words[0];
    first_word = &defaults_b->unk0;
    block->words[1] = defaults_a->words[1];
    block->words[2] = defaults_a->words[2];
    block->words[3] = defaults_a->words[3];

    position->words.unk0 = *first_word;
    position->words.unk4 = defaults_b->unk4;
    position->words.unk8 = defaults_b->unk8;

    header->display = &block->display;
    header->position = position;
    header->unk_00 = 0;

    header->display->x = -0x58;
    header->display->y = -0x40;
    header->display->depth = 0x200;
    header->position->position.rotation_y = 0x400;
    header->position->position.offset_x = -0x50;
    header->display->mode = 4;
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
    parts[MENU_PART_AUXILIARY_LABEL]->handler = 0;
    parts[MENU_PART_TOP_ROW]->handler = 0;
    parts[MENU_PART_TOP_ROW]->position->x = 0x58;
    parts[MENU_PART_PROGRESS_BAR]->handler =
        &panel->commands->bar;
    draw_menu_progress_bar(panel, 0, 1);
    slot_index = 6;
    row_x = 0x58;
    row_y = 0x90;
    widget_slot = &parts[MENU_PART_ROWS];
    do {
        (*widget_slot)->handler = 0;
        (*widget_slot)->position->x = row_x;
        slot_index += 1;
        widget_data = (*widget_slot)->position;
        widget_slot++;
        widget_data->y = row_y;
        row_y += 0x10;
    } while (slot_index < 0xE);
    parts[MENU_PART_BOTTOM_ROW]->position->x = 0x4C;
    parts[MENU_PART_BOTTOM_ROW]->handler = 0;
}

/*
 * Stores the parent node and body, sets the fade limit and clears the count. Installs the
 * value-fade callback.
 */
void initialize_menu_record_range(MenuProgressState *progress, ObjectNodeHeader *parent, s32 value) {
    progress->parent = parent;
    progress->parent_body = NODE_BODY(parent);
    progress->maximum = 4;
    progress->initial_resource_kind = value;
    progress->current = 0;
    NODE_HEADER(progress)->update_callback = advance_menu_value_fade;
}

/*
 * Initializes the range and fade state, binds the three embedded header records, and initializes
 * panel rows through the linked entry pointer.
 */
void initialize_menu_object_from_data(MenuProgressState *panel, ObjectNodeHeader *parent, s32 initial_resource_kind) {
    initialize_menu_record_range(panel, parent, initial_resource_kind);
    initialize_menu_header_records(panel, &panel->display_binding,
        &panel->display_block, &panel->header_position);
    initialize_menu_panel_rows(panel, panel->entries);
}

/* Allocates menu entries and their shared data buffer, returning 1 when both allocations succeed. */
s32 allocate_menu_object_buffers(MenuPanelBody *object, s32 buffer_param)
{
    s32 success = 0;
    MenuProgressState *progress = &object->progress;
    u16 **buffers = object->buffers;
    ItemMenuPart **allocated_parts;

    allocated_parts = rebuild_pointer_pool(buffers, buffer_param, 8);
    progress->entries = allocated_parts;
    if (allocated_parts != 0) {
        MenuProgressCommands *commands = append_allocated_node_body(buffers, 8);

        progress->commands = commands;
        if (commands != 0) {
            progress->display_position.words.unk0 = display_vector_defaults.unk0;
            progress->display_position.words.unk4 = display_vector_defaults.unk4;
            progress->display_position.words.unk8 = display_vector_defaults.unk8;
            set_menu_part_vectors(progress->entries, &progress->display_position, 15);
            success = 1;
        }
    }
    return success;
}

/* Resets menu selection, builds its entry links, clears row resources, and installs the update callback. */
void initialize_menu_object_state(ObjectNodeHeader *node, s32 initial_value) {
    MenuProgressState *state;

    state = NODE_BODY(node);
    state->mode = 0;
    state->display_binding.position->position.rotation_y = 0;
    state->resource.kind = initial_value;
    state->cell_index = 0;
    dispatch_menu_state_update(&state->resource.kind, state->mode, 0, state->resource_argument);
    initialize_menu_record_for_mode(state->commands, state->mode);
    state->linked_parts = link_menu_record_nodes(state->entries);
    clear_menu_value_objects(state->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(state)->update_callback = dispatch_menu_update_callback;
}

/* Initializes menu mode 1, builds its entry links, clears row resources, and installs the update callback. */
void install_menu_object_handler(ObjectNodeHeader *node) {
    MenuProgressState *object_state;

    object_state = NODE_BODY(node);
    object_state->mode = 1;
    object_state->display_binding.position->position.rotation_y = 0;
    object_state->cell_index = 0;
    object_state->resource_argument = object_state->parent_body->item_index;
    object_state->resource.kind = object_state->initial_resource_kind;
    dispatch_menu_state_update(&object_state->resource.kind, object_state->mode, 0,
        object_state->resource_argument);
    initialize_menu_record_for_mode(object_state->commands, object_state->mode);
    object_state->linked_parts = link_menu_record_nodes(object_state->entries);
    clear_menu_value_objects(object_state->entries);
    mark_menu_object_ready(node);
    NODE_HEADER(object_state)->update_callback = dispatch_menu_update_callback;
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
        if (allocate_menu_object_buffers(sub, 15) != 0) {
            obj->sprite = (struct SpriteFrameState *)&sub->progress.display_binding;
            sub->progress.linked_parts = build_menu_entry_chain(sub->progress.entries);
            initialize_menu_object_from_data(&sub->progress, parent, descriptor_value);
            register_node(obj, draw_tinted_node_sprites_scratch);
            clear_menu_embedded_state(obj);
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
    do {
        slot_index += 1;
        flag_optional_object_for_removal((*value_slot)->handler);
        (*value_slot)->handler = 0;
        value_slot += 1;
    } while (slot_index < 0xE);
    flag_optional_object_for_removal(parts[MENU_PART_BOTTOM_ROW]->handler);
}

/* Retires menu resources and its linked object, releases buffers, and marks the menu itself for removal. */
void retire_menu_object(ObjectNodeHeader *header)
{
    MenuPanelBody *body;
    u16 objectFlags;
    s32 globalFlags;

    if (header != 0) {
        body = NODE_BODY(header);
        clear_menu_value_objects(body->progress.entries);
        flag_object_for_removal(body->progress.resource.names);
        release_null_terminated_entries(body->buffers);
        objectFlags = header->flags;
        globalFlags = object_flag_block.flags;
        header->flags = objectFlags | NODE_REMOVE;
        object_flag_block.flags = globalFlags | OBJECT_REMOVE_PENDING;
    }
}

/* Clear the panel state and hide its cursor and decoration. */
void clear_menu_embedded_state(ObjectNodeHeader *node) {
    MenuProgressState *state;

    state = NODE_BODY(node);
    state->enabled = 0;
    clear_menu_state_values(state->entries);
}

/* Sets the menu ready flag to one. */
void mark_menu_object_ready(ObjectNodeHeader *node) {
    MenuProgressState *state = NODE_BODY(node);
    state->enabled = 1;
}

/* Writes four 12-byte packets from two templates and the supplied coordinates, including offset copies. */
ColorCommand *build_menu_draw_packets(ColorCommand *packet, void *coords) {
    u32 packet_type;
    u8 *coord_bytes = coords;

    packet->color = menu_line_dark_color;
    packet->code = 0x48;
    packet->x = coord_bytes[0];
    packet->y = coord_bytes[2];
    packet->width = coord_bytes[4];
    packet->height = coord_bytes[6];

    packet++;

    packet->color = menu_line_dark_color;
    packet->code = 0x48;
    packet->x = coord_bytes[0];
    packet->y = coord_bytes[2];
    packet->width = coord_bytes[4] + 1;
    packet->height = coord_bytes[6] + 1;

    packet++;

    packet->color = menu_line_light_color;
    packet->code = 0x48;
    packet->x = coord_bytes[0];
    packet->y = coord_bytes[2];
    packet->width = coord_bytes[4];
    packet->height = coord_bytes[6];
    packet_type = 3;
    packet->flags = packet_type;

    packet++;

    packet->color = menu_line_light_color;
    packet->code = 0x48;
    packet->x = coord_bytes[0];
    packet->y = coord_bytes[2];
    packet->width = coord_bytes[4] + 1;
    packet->height = coord_bytes[6] + 1;
    packet->flags = packet_type;
    return packet;
}

/* Copies the two line commands and returns their destination. */
PackedMenuLine *copy_menu_record_template(PackedMenuLine *dest) {
    dest[0] = menu_record_template.lines[0];
    dest[1] = menu_record_template.lines[1];
    return dest;
}
