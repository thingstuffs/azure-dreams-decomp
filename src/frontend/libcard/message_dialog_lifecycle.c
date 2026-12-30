#include "slus.h"
#include "frontend/libcard/message_dialog_lifecycle.h"
#include "shared/object_node.h"
#include "frontend/libcard.h"
#include "engine/scene.h"
#include "frontend/libcard/message_dialog.h"
#include "shared/object_node_flags.h"
#include "frontend/libcard/message_callbacks_api.h"

/* Record the longest of the five lines and the line count up to the last nonempty one, at least 1. */
void card_boot_measure_five_line_message(CardMenuEntry *entry) {
    u8 **strings;
    u8 *text;
    u8 *next_text;
    s32 longest;
    s32 last_nonempty;
    s32 length;
    s32 string_index;
    u8 character;

    longest = 0;
    last_nonempty = longest;
    string_index = longest;
    strings = entry->lines;
    do {
        length = 0;
        text = *strings;
        goto check;
        do {
            length++;
            text = next_text;
            last_nonempty = string_index;
            if (longest < length) {
                longest = length;
            }
check:
            character = *text;
            next_text = text + 1;
        } while (character != 0);
        string_index++;
        strings++;
    } while (string_index < 5);
    entry->max_line_bytes = longest;
    entry->line_count = last_nonempty + 1;
}

/* Stores the message dialog's owner, result pointer, entry index and mode, and measures the five line message. */
void card_boot_bind_message_dialog_record(CardMessageDialogBody *dialog, ObjectNodeHeader *owner, s32 entry_index,
                                          s32 mode, s32 *result) {
    dialog->owner = owner;
    dialog->result = result;
    dialog->entry_index = entry_index;
    dialog->mode = mode;
    card_boot_measure_five_line_message(&card_menu_entry_values[entry_index]);
}

/* Bind and measure the message, then initialize the dialog's display templates and drawing packets. */
void card_boot_initialize_message_dialog_layout(CardMessageDialogBody *dialog, ObjectNodeHeader *owner, s32 entry_index,
                                                s32 mode, s32 *result) {
    card_boot_bind_message_dialog_record(dialog, owner, entry_index, mode, result);
    card_boot_initialize_message_render_templates(&dialog->display, &dialog->frame_block, &dialog->frame_vector);
    card_boot_init_dialog_packets(dialog);
}

/* Initialize the object from its table entry and select its callback. */
void card_boot_activate_message_dialog(CardMessageDialogBody *dialog) {
    void *callback;

    card_boot_build_message_window_packets(dialog->window_packets, dialog);
    card_boot_layout_five_entry_list(dialog);
    dialog->selected_choice = card_menu_entry_values[dialog->entry_index].default_choice;
    card_boot_update_message_choice_highlight(dialog);
    if (dialog->mode == CARD_DIALOG_PROGRESS) {
        callback = card_boot_close_dialog_when_response_clears;
    } else {
        callback = card_boot_handle_message_dialog_input;
    }
    NODE_HEADER(dialog)->update_callback = callback;
}

static __inline__ void set_handler(ObjectNodeHeader *base) {
    base->update_callback = card_boot_activate_message_dialog;
}

/* Opens the card message dialog with the given message and mode for the owner, closing one already open first.
 * Returns its node. */
ObjectNodeHeader *card_boot_create_or_reset_message_dialog(ObjectNodeHeader *owner, s32 entry_index, s32 mode,
                                                           s32 *result) {
    ObjectNodeHeader *base;
    CardMessageDialogBody *dialog;

    base = &card_boot_message_dialog_node.header;
    dialog = NODE_BODY(base);
    if (find_active_list_node(base) == NULL) {
        base = init_scene_object_in_buffer(0, base, 0x27A);
        register_node(base, card_boot_render_panel_hierarchy);
    } else {
        card_boot_close_message_dialog(dialog->mode != CARD_DIALOG_PROGRESS);
        base->flags &= ~NODE_REMOVE;
        bzero(dialog, 0x9C8);
    }
    card_boot_initialize_dialog_draw_nodes(dialog, 7);
    base->sprite = (struct SpriteFrameState *)&dialog->display;
    dialog->display.next = card_boot_link_message_display_entries(dialog->entries);
    card_boot_initialize_message_dialog_layout(dialog, owner, entry_index, mode, result);
    set_handler(base);
    return base;
}
