/* Paged menu records, cursor input, widget setup, resource lifetime, and drawing packets. */
#include "engine/graphics.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "dungeon/menu.h"
#include "dungeon/menu/entries.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/texture.h"
#include "engine/util/field_buffer.h"
#include "slus/data.h"
#include "shared/game_state.h"
#include "slus.h"
#include "shared/item_menu.h"


/* Hide the grid cursor and its decoration. */
void clear_menu_state_values(MenuPanelParts *parts) {
    parts->auxiliary_label->handler = 0;
    parts->top_row->handler = 0;
}

/* Restore the cursor marker and the row's gradient commands. */
void set_entry_destination_and_value(MenuPanelParts *parts, u8 *commands) {
    parts->auxiliary_label->handler = &D_800789B8;
    parts->top_row->handler = commands;
}

/* Positions the menu cursor and its decoration at the selected cell in a nine-column page. */
void position_menu_grid_entries(MenuPanelParts *parts, s32 cell_index) {
    s32 row_y;
    s32 x_offset;
    s32 column_x;
    ItemMenuPart *decoration;
    ItemMenuPartPosition *position;
    ItemMenuPart *decoration_row;

    column_x = ((cell_index % 72) % 9) * 0xB;
    parts->auxiliary_label->position->x = (s16)(column_x - 0x2B);
    row_y = ((cell_index % 72) / 9) * 0x10;
    parts->auxiliary_label->position->y = (s16)(row_y + 0xF);
    decoration = parts->top_row;
    x_offset = ((ovl_1831cd8_81811D0C_S_80026D0C_4 *)(decoration->handler))->unk_0A;
    position = decoration->position;
    x_offset = (u32)x_offset >> 1;
    x_offset -= 0x29;
    position->x = (s16)(column_x + x_offset);
    /* BYTES: Reload the decoration into a separate local for the vertical position. */
    decoration_row = parts->top_row;
    decoration_row->position->y =
        (s16)(row_y + ((((ovl_1831cd8_81811D0C_S_80026D0C_6 *)(decoration_row->handler))->unk_0B >> 1) + 0xF));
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
        if ((value == target_value) && (GAME_STATE->text_records[index].text[17] == prefix_value)) {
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
            GAME_STATE->text_records[index].text[17] == prefix_value) {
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
            GAME_STATE->text_records[i].text[17] == match_byte_1) {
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
    ovl_1831cd8_81812008_Entry19 *entries;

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
            entries = (ovl_1831cd8_81812008_Entry19 *)0x800157C0;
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
void *refresh_menu_record_resource(Rec_func_80027328_arg0 *record, s32 resource_arg) {
    flag_object_for_removal(record->unk_08);
    record->unk_04 = get_indexed_string_half_length(record->unk_00);
    record->unk_08 = configure_menu_resource(record->unk_00, resource_arg);
    return record;
}

/*
 * Flags the old resource for removal, counts matching entries, and packs a replacement resource
 * using that count; returns the record.
 */
void *rebuild_menu_resource(Rec_func_80027328_arg0 *record, s32 resource_arg) {
    s32 resource_value;

    flag_object_for_removal(record->unk_08);
    resource_value = count_menu_entry_matches(record->unk_00);
    record->unk_04 = resource_value;
    record->unk_08 = pack_selected_menu_entries(record->unk_00, resource_arg, resource_value);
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
void reset_menu_countdown_object(void *record) {
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)record - 0x10))->unk_00 = (void *)tick_menu_countdown;
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)record - 0x10))->unk_10 = (s32) ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)record - 0x10))->unk_14;
    reset_object_to_default_data(((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)record - 0x10))->unk_54);
    clear_menu_embedded_state(NODE_HEADER(record));
}

/* Handles grid movement with button repeat, selection and cancel actions, and page changes. */
void handle_menu_grid_input(ovl_1831cd8_818124F0_S_800274F0_Arg *menu) {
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
    if (pressed_buttons & 0x20) {
        SD_Call(AUDIO_CANCEL);
        reset_menu_countdown_object(menu);
        return;
    }
    if (pressed_buttons & 0x10) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        set_item_state_from_object(menu->unk44);
        return;
    }
    if (pressed_buttons & 0x40) {
        SD_Call(AUDIO_MENU_CONFIRM);
        dispatch_menu_state_update(&menu->unk38, menu->unk14,
                      (menu->unk8 / 72) * 72, menu->unk28);
        write_text_and_advance_selection(get_second_work_value(menu->unk44),
                      menu->unk40 + ((menu->unk8 % 72) * 2));
        if (menu->unk14 == 1 ||
            has_available_object(menu->unk48->unk28) != 0) {
            reset_menu_countdown_object(menu);
            set_item_state_from_object(menu->unk44);
        }
        return;
    }

    if (held_buttons & 0xF000) {
        if (pressed_buttons & 0xF000) {
            menu->unkC = 0;
            pressed_buttons = (input->pressed_buttons);
            if (pressed_buttons & 0x8000) {
                index_step = -1;
            } else if (pressed_buttons & 0x2000) {
                index_step = 1;
            } else if (pressed_buttons & 0x1000) {
                index_step = -9;
            } else if (pressed_buttons & 0x4000) {
                index_step = 9;
            }
        } else {
            repeat_ticks = menu->unkC;
            if (repeat_ticks >= 9) {
                menu->unkC = repeat_ticks - 1;
                repeat_buttons = input->buttons;
                if (repeat_buttons & 0x8000) {
                    index_step = -1;
                } else if (repeat_buttons & 0x2000) {
                    index_step = 1;
                } else if (repeat_buttons & 0x1000) {
                    index_step = -9;
                } else if (repeat_buttons & 0x4000) {
                    index_step = 9;
                }
            } else {
                menu->unkC = repeat_ticks + 1;
            }
        }
    }

    if (index_step == 0)
        return;
    SD_Call(AUDIO_CURSOR_MOVE);
    selected_index = menu->unk8;
    item_count = menu->unk3C;
    next_index = selected_index + index_step;
    remaining_items = item_count - next_index;
    if (!(remaining_items > 0 && item_count >= remaining_items))
        return;
    menu->unk8 = next_index;
    if ((next_index - index_step) / 72 == next_index / 72) {
        position_menu_grid_entries(menu->entries, next_index);
        return;
    }
    clear_menu_state_values(menu->entries);
    *(void **)((u8 *)menu - 0x10) = (void *)run_menu_countdown_callback;
    menu->unk0 = menu->unk4;

    return;
}

/* Handles vertical menu movement with button repeat, text selection, and close or cancel actions. */
void handle_menu_button_input(void *menu_arg) {
    ovl_1831cd8_818127A8_S_800277A8_1 *menu = menu_arg;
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
        ((ovl_1831cd8_818127A8_S_800277A8_1_pre *)menu)[-1].unk_00 = (void *)tick_menu_countdown;
        menu->unk_00 = menu->unk_04;
        clear_menu_embedded_state(NODE_HEADER(menu));
        reset_object_to_default_data(menu->unk_44);
        return;
    }

    if (buttons & 0x10) {
        SD_Call(AUDIO_MENU_CONFIRM);
        reset_menu_countdown_object(menu);
        set_item_state_from_object(menu->unk_44);
        return;
    }

    if (buttons & 0x40) {
        SD_Call(AUDIO_MENU_CONFIRM);
        dispatch_menu_state_update((u8 *)menu + 0x38, menu->unk_14,
                      (menu->unk_08 / 72) * 72,
                      menu->unk_28);
        copy_string_to_object_buffer(get_second_work_value(menu->unk_44),
                      menu->unk_40 +
                      (menu->unk_08 % 72) * 2);
        return;
    }

    if (held_buttons & 0x5000) {
        if (buttons & 0x5000) {
            menu->unk_0C = 0;
            buttons = (input->pressed_buttons);
            if (buttons & 0x1000) {
                cursor_step = -9;
            } else if (buttons & 0x4000) {
                cursor_step = 9;
            }
        } else {
            repeat_count = menu->unk_0C;
            if (repeat_count >= 9) {
                menu->unk_0C = repeat_count - 1;
                buttons = input->buttons;
                if (buttons & 0x1000) {
                    cursor_step = -9;
                } else if (buttons & 0x4000) {
                    cursor_step = 9;
                }
            } else {
                menu->unk_0C = repeat_count + 1;
            }
        }
    }

    if (cursor_step == 0) {
        return;
    }

    SD_Call(AUDIO_CURSOR_MOVE);
    new_offset = menu->unk_08 + cursor_step;
    row_count = menu->unk_3C;
    rows_left = row_count - new_offset / 9;
    if (rows_left <= 0 || row_count < rows_left) {
        return;
    }

    old_offset = new_offset - cursor_step;
    menu->unk_08 = new_offset;
    if (new_offset / 72 != old_offset / 72) {
        clear_menu_state_values(menu->entries);
        ((ovl_1831cd8_818127A8_S_800277A8_1_pre *)menu)[-1].unk_00 = (void *)run_menu_countdown_callback;
        menu->unk_00 = menu->unk_04;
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
        NODE_HEADER(record)->update_callback = (void *)update_enabled_menu_callback;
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
    build_tinted_gradient_rect(state->gradient_commands + 0x18,
                               (const u8 *)&rect, &shared_primitive_color.c.r);
}

/*
 * Writes the ratio numerator times 0x90 divided by denominator into the linked entry halfword at
 * offset 0x0A.
 */
void store_scaled_menu_ratio(MenuPanelParts *parts, s32 numerator, s32 denominator) {
    parts->labels[1]->position->y =
        (s16) ((s32) (numerator * 0x90) / denominator);
}

/* Positions eight menu row objects using a shared scaled vertical offset and 16-pixel spacing. */
void position_scaled_entries(MenuPanelParts *parts, s32 scale_numerator, s32 scale_denominator) {
    s32 scaled_value;
    s32 entry_index;
    s32 scaled_numerator;
    s32 entry_offset;
    ItemMenuPart **object_entry;
    ItemMenuPart *object;

    entry_index = 6;
    scaled_numerator = scale_numerator * 0x90;
    entry_offset = -0x90;
    object_entry = parts->rows;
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
void refresh_menu_entry_resources(MenuPanelParts *parts, void *resource_names)
{
    MenuRowName name_buffer;
    s32 name_offset;
    s32 entry_index;
    ItemMenuPart **entry_slot;

    entry_index = 6;
    entry_slot = parts->rows;
    name_offset = 0;
    for (;;) {
        ItemMenuPart *entry = *entry_slot;
        ItemMenuPartPosition *position = entry->position;
        s32 row_y = position->y;
        name_buffer.prefix = menu_entry_name_prefix;

        if (row_y >= 0x79) {
            if (entry->handler == 0) {
                strncat(&name_buffer, (u8 *)resource_names + name_offset, 0x12);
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
    refresh_menu_entry_resources(object->entries, object->resource_names);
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
    refresh_menu_entry_resources(state->entries, state->resource_names);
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
        set_entry_destination_and_value(state->entries, state->gradient_commands);
        position_menu_grid_entries(state->entries, state->cell_index);
        NODE_HEADER(state)->update_callback = (void *)advance_enabled_menu_stream;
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
        NODE_HEADER(state)->update_callback = (void *)advance_enabled_menu_stream;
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
        dispatch_menu_state_update((u8 *)state + 0x38, state->mode, (state->cell_index / 72) * 72, state->resource_argument);
        NODE_HEADER(state)->update_callback = (void *)dispatch_menu_update_callback;
    }
    invoke_enabled_menu_callback(state);
}

/*
 * Reduces the linked fade halfword from 0x400 using the counter-to-limit ratio and advances the
 * counter. Switches to the enabled updater and clears the count after the limit.
 */
void advance_menu_value_fade(void *state) {
    s32 nextStep;

    ((ovl_1831cd8_81812F34_S_80027F34_2 *)(((ovl_1831cd8_81812F34_S_80027F34_1 *)state)->unk_80))->unk_02 =
        (s16) (0x400 - ((s32) (((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_10
        << 0xA) / (s32) ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_14));
    nextStep = ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_10 + 1;
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_10 = nextStep;
    if (((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_14 < nextStep) {
        ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_10 = 0;
        ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_00 = (void *)update_enabled_menu_callback;
    }
    invoke_enabled_menu_callback(state);
}

/*
 * Calls build_reverse_indexed_chain with nodes, & menu_context_chain_indices, 15 and returns its
 * result.
 */
S_800491F4 *link_menu_record_nodes(S_800491F4 **nodes) {
    return build_reverse_indexed_chain(nodes, &menu_context_chain_indices, 15);
}

/* Calls build_reverse_indexed_chain with nodes, menu_entry_chain_indices, 15 and returns its result. */
S_800491F4 *build_menu_entry_chain(S_800491F4 **nodes) { return build_reverse_indexed_chain(nodes, menu_entry_chain_indices, 15); }

/*
 * Copies the menu template and, for mode one, overrides both pairs of halfwords with -0x31 and
 * 0x63; returns the object.
 */
void *initialize_menu_record_for_mode(ovl_1831cd8_81812FF4_S_80027FF4_0 *object, s32 mode) {
    copy_menu_record_template(object);
    if (mode == 1) {
        object->unk_02 = -0x31;
        object->unk_0E = -0x31;
        object->unk_0A = 0x63;
        object->unk_16 = 0x63;
    }
    return object;
}

/* Copies default header records, links their buffers, and sets menu position and display fields. */
void initialize_menu_header_records(void *unused, ovl_1831cd8_81813050_Header *header, ovl_1831cd8_81813050_Template0 *record_a, ovl_1831cd8_81813050_Record1 *record_b) {
    MenuDisplayBlock *defaults_a = &display_block_defaults;
    DisplayPositionWords *defaults_b = &display_vector_defaults;
    s32 *first_word;

    record_a->unk0 = defaults_a->words[0];
    first_word = &defaults_b->unk0;
    record_a->unk4 = defaults_a->words[1];
    record_a->unk8 = defaults_a->words[2];
    record_a->unkC = defaults_a->words[3];

    ((ovl_1831cd8_81813050_Template1 *)record_b)->unk0 = *first_word;
    ((ovl_1831cd8_81813050_Template1 *)record_b)->unk4 = defaults_b->unk4;
    record_b->unk8 = defaults_b->unk8;

    header->unk4 = (ovl_1831cd8_81813050_Record0 *)record_a;
    header->unk8 = record_b;
    header->unk0 = 0;

    header->unk4->unk8 = -0x58;
    header->unk4->unkA = -0x40;
    header->unk4->unkC = 0x200;
    header->unk8->unk2 = 0x400;
    header->unk8->unk6 = -0x50;
    header->unk4->unkF = 4;
}

/* Assigns panel widgets, initializes the progress bar, and positions eight text rows. */
void initialize_menu_panel_rows(MenuProgressState *panel, MenuPanelParts *parts) {
    s16 row_y;
    s16 row_x;
    s32 slot_index;
    ItemMenuPart **widget_slot;
    ItemMenuPartPosition *widget_data;

    parts->labels[0]->handler = &menu_panel_primary_label_commands;
    parts->labels[1]->handler = &menu_panel_ratio_indicator_commands;
    initialize_scaled_entry_cursor(&panel->cursor, &name_list_cursor_template, parts->cursor_value);
    parts->auxiliary_label->handler = 0;
    parts->top_row->handler = 0;
    parts->top_row->position->x = 0x58;
    parts->progress_bar->handler =
        panel->gradient_commands + 0x18;
    draw_menu_progress_bar(panel, 0, 1);
    slot_index = 6;
    row_x = 0x58;
    row_y = 0x90;
    widget_slot = parts->rows;
    do {
        (*widget_slot)->handler = 0;
        (*widget_slot)->position->x = row_x;
        slot_index += 1;
        widget_data = (*widget_slot)->position;
        widget_slot++;
        widget_data->y = row_y;
        row_y += 0x10;
    } while (slot_index < 0xE);
    parts->bottom_row->position->x = 0x4C;
    parts->bottom_row->handler = 0;
}

/*
 * Stores a 0x20-wide range and the supplied value, sets mode 4, clears the count, and installs the
 * value-fade callback.
 */
void initialize_menu_record_range(void *record, s32 range_start, s32 value) {
    *(s32 *)((u8 *)record + 0x44) = range_start;
    range_start += 0x20;
    *(s32 *)((u8 *)record + 0x04) = 4;
    *(s32 *)((u8 *)record + 0x48) = range_start;
    *(s32 *)((u8 *)record + 0x18) = value;
    *(s32 *)record = 0;
    *(u8 **)((u8 *)record - 0x10) = (void *)advance_menu_value_fade;
}

/*
 * Initializes the range and fade state, binds the three embedded header records, and initializes
 * panel rows through the linked entry pointer.
 */
void initialize_menu_object_from_data(void *object, s32 init_value, s32 init_value_2) {
    initialize_menu_record_range(object, init_value, init_value_2);
    initialize_menu_header_records(object, object + 0x78, object + 0x50, object + 0x60);
    initialize_menu_panel_rows(object, ((MenuProgressState *)object)->entries);
}

/* Allocates menu entries and their shared data buffer, returning 1 when both allocations succeed. */
s32 allocate_menu_object_buffers(MenuPanelBody *object, s32 buffer_param)
{
    s32 success = 0;
    MenuProgressState *progress = &object->progress;
    s32 *buffers = object->buffers;
    s32 *allocated_parts;

    allocated_parts = rebuild_pointer_pool(buffers, buffer_param, 8);
    progress->entries = (MenuPanelParts *)allocated_parts;
    if (allocated_parts != 0) {
        u8 *gradient_commands = append_allocated_node_body(buffers, 8);

        progress->gradient_commands = gradient_commands;
        if (gradient_commands != 0) {
            progress->display_position.unk0 = display_vector_defaults.unk0;
            progress->display_position.unk4 = display_vector_defaults.unk4;
            progress->display_position.unk8 = display_vector_defaults.unk8;
            set_menu_part_vectors((ItemMenuPart **)progress->entries, &progress->display_position, 15);
            success = 1;
        }
    }
    return success;
}

/* Resets menu selection, builds its entry links, clears row resources, and installs the update callback. */
void initialize_menu_object_state(s32 object_addr, s32 initial_value) {
    void *state;

    state = object_addr + 0x20;
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_24 = 0;
    ((ovl_1831cd8_81813320_S_80028320_2 *)(((ovl_1831cd8_81813320_S_80028320_1 *)state)->unk_80))->unk_02 = 0;
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_48 = initial_value;
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_18 = 0;
    dispatch_menu_state_update(object_addr + 0x58, ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_24, 0,
        ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_38);
    initialize_menu_record_for_mode(((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_5C, ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_24);
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_94 = (s32)link_menu_record_nodes(((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_98);
    clear_menu_value_objects(((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_98);
    mark_menu_object_ready(object_addr);
    ((ovl_1831cd8_81813320_S_80028320_0 *)((u8 *)state - 0x10))->unk_00 = (void *)dispatch_menu_update_callback;
}

/* Initializes menu mode 1, builds its entry links, clears row resources, and installs the update callback. */
void install_menu_object_handler(s32 object_addr) {
    ovl_1831cd8_818133B4_S_800283B4_0 *object_state;

    object_state = (ovl_1831cd8_818133B4_S_800283B4_0 *)(unsigned long)(object_addr + 0x20);
    object_state->unk_14 = 1;
    ((ovl_1831cd8_818133B4_S_800283B4_1 *)(object_state->unk_80))->unk_02 = 0;
    object_state->unk_08 = 0;
    object_state->unk_28 = ((ovl_1831cd8_818133B4_S_800283B4_2 *)(object_state->unk_48))->unk_1C;
    object_state->unk_38 = object_state->unk_18;
    dispatch_menu_state_update(object_addr + 0x58, object_state->unk_14, 0,
        object_state->unk_28);
    initialize_menu_record_for_mode(object_state->unk_4C, object_state->unk_14);
    object_state->unk_84 = (s32)link_menu_record_nodes(object_state->unk_88);
    clear_menu_value_objects(object_state->unk_88);
    mark_menu_object_ready(object_addr);
    ((ovl_1831cd8_818133B4_S_800283B4_0_pre *)object_state)[-1].unk_00 = (void *)dispatch_menu_update_callback;
}

/* Allocates a menu child and its buffers, initializes its data and drawing, and retires failed
   allocations. */
void *create_menu_child_object(s32 parent_obj, s32 descriptor_value)
{
    MenuPanelNode *obj;
    MenuPanelBody *sub;

    obj = allocate_flagged_object_node(0);
    if (obj != 0) {
        sub = &obj->body;
        if (allocate_menu_object_buffers(sub, 15) != 0) {
            obj->header.sprite = (struct SpriteFrameState *)((u8 *)obj + 0x98);
            sub->progress.linked_parts = build_menu_entry_chain((S_800491F4 **)sub->progress.entries);
            initialize_menu_object_from_data(&sub->progress, parent_obj, descriptor_value);
            register_node(obj, (void *)draw_tinted_node_sprites_scratch);
            clear_menu_embedded_state(&obj->header);
        } else {
            release_null_terminated_entries(sub->buffers);
            obj->header.flags |= NODE_REMOVE;
            obj = 0;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    return obj;
}

/* Marks the eight row resources and final widget resource for removal, clearing the row pointers. */
void clear_menu_value_objects(void *state) {
    void ***value_slot;
    s32 slot_index;

    slot_index = 6;
    value_slot = state + 0x18;
    do {
        slot_index += 1;
        flag_optional_object_for_removal(**value_slot);
        **value_slot = 0;
        value_slot += 1;
    } while (slot_index < 0xE);
    flag_optional_object_for_removal(**(void ***)((u8 *)state + 0x38));
}

/* Retires menu resources and its linked object, releases buffers, and marks the menu itself for removal. */
void retire_menu_object(void *object)
{
    ObjectNodeHeader *header = object;
    MenuPanelBody *body;
    u16 objectFlags;
    s32 globalFlags;

    if (header != 0) {
        body = NODE_BODY(header);
        clear_menu_value_objects(body->progress.entries);
        flag_object_for_removal(body->progress.resource_names);
        release_null_terminated_entries(body->buffers);
        objectFlags = header->flags;
        globalFlags = object_flag_block.flags;
        header->flags = objectFlags | NODE_REMOVE;
        object_flag_block.flags = globalFlags | OBJECT_REMOVE_PENDING;
    }
}

/* Clear the panel state and hide its cursor and decoration. */
void clear_menu_embedded_state(ObjectNodeHeader *node) {
    ovl_1831cd8_81813620_S_80028620_0 *state;

    state = NODE_BODY(node);
    state->unk_20 = 0;
    clear_menu_state_values(state->unk_88);
}

/* Sets the menu ready flag to one. */
void mark_menu_object_ready(ovl_1831cd8_81813648_ReadyState *state) { state->ready = 1; }

/* Writes four 12-byte packets from two templates and the supplied coordinates, including offset copies. */
void *build_menu_draw_packets(void *packet, void *coords) {
    u32 packet_type;
    u8 *coord_bytes = coords;

    *(u32 *)((u8 *)packet + 4) = menu_line_dark_color;
    *((u8 *)packet + 1) = 0x48;
    *((u8 *)packet + 2) = coord_bytes[0];
    *((u8 *)packet + 3) = coord_bytes[2];
    *((u8 *)packet + 0xA) = coord_bytes[4];
    *((u8 *)packet + 0xB) = coord_bytes[6];

    packet = (u8 *)packet + 0xC;

    *(u32 *)((u8 *)packet + 4) = menu_line_dark_color;
    *((u8 *)packet + 1) = 0x48;
    *((u8 *)packet + 2) = coord_bytes[0];
    *((u8 *)packet + 3) = coord_bytes[2];
    *((u8 *)packet + 0xA) = coord_bytes[4] + 1;
    *((u8 *)packet + 0xB) = coord_bytes[6] + 1;

    packet = (u8 *)packet + 0xC;

    *(u32 *)((u8 *)packet + 4) = menu_line_light_color;
    *((u8 *)packet + 1) = 0x48;
    *((u8 *)packet + 2) = coord_bytes[0];
    *((u8 *)packet + 3) = coord_bytes[2];
    *((u8 *)packet + 0xA) = coord_bytes[4];
    *((u8 *)packet + 0xB) = coord_bytes[6];
    packet_type = 3;
    *((u8 *)packet + 0) = packet_type;

    packet = (u8 *)packet + 0xC;

    *(u32 *)((u8 *)packet + 4) = menu_line_light_color;
    *((u8 *)packet + 1) = 0x48;
    *((u8 *)packet + 2) = coord_bytes[0];
    *((u8 *)packet + 3) = coord_bytes[2];
    *((u8 *)packet + 0xA) = coord_bytes[4] + 1;
    *((u8 *)packet + 0xB) = coord_bytes[6] + 1;
    *((u8 *)packet + 0) = packet_type;
    return packet;
}

/* Copies both unaligned chunks of menu_record_template to the destination and returns it. */
ovl_1831cd8_81813774_UnalignedBlock12 *copy_menu_record_template(ovl_1831cd8_81813774_UnalignedBlock12 *dest) {
    dest[0] = menu_record_template.chunks[0];
    dest[1] = menu_record_template.chunks[1];
    return dest;
}
