#include "slus.h"
/* Message dialog lifecycle. */
#include "frontend/libcard/message_dialog_lifecycle_g00381.h"
#include "shared/object_node.h"
#include "frontend/libcard.h"
#include "engine/scene.h"
#include "frontend/libcard/message_dialog.h"
#include "shared/object_node_flags.h"
#include "frontend/libcard/message_callbacks_api.h"

/* Record the longest of the five lines and the line count up to the last nonempty one, at least 1. */
void card_boot_measure_five_line_message(CardMenuEntry *entry)
{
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
void card_boot_bind_message_dialog_record(CardMessageDialogBody *dialog, ObjectNodeHeader *owner, s32 entry_index, s32 value_0c, s32 *result) {
    dialog->owner = owner;
    dialog->result = result;
    dialog->entry_index = entry_index;
    dialog->mode = value_0c;
    card_boot_measure_five_line_message(&card_menu_entry_values[entry_index]);
}

/* Sets record fields, processes its embedded data, and updates the record. */
void card_boot_initialize_message_dialog_layout(CardMessageDialogBody *dialog, ObjectNodeHeader *owner, s32 entry_index, s32 value_0c, s32 *result) {
    card_boot_bind_message_dialog_record(dialog, owner, entry_index, value_0c, result);
    card_boot_initialize_message_render_templates(dialog->display_data, &dialog->frame_block, &dialog->frame_vector);
    card_boot_init_dialog_packets(dialog);
}

/* Initialize the object from its table entry and select its callback. */
void card_boot_activate_message_dialog(CardMessageDialogBody *dialog)
{
    void *callback;

    card_boot_build_message_window_packets(dialog->window_packets, dialog);
    card_boot_layout_five_entry_list(dialog);
    dialog->selected_choice = card_menu_entry_values[dialog->entry_index].default_choice;
    card_boot_update_message_choice_highlight(dialog);
    if (dialog->mode == 2) {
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
ObjectNodeHeader *card_boot_create_or_reset_message_dialog(ObjectNodeHeader *owner, s32 entry_index, s32 value_0c, s32 *result) {
    ObjectNodeHeader *base;
    CardMessageDialogBody *context;

    base = card_boot_message_dialog_node;
    context = NODE_BODY(base);
    if (find_active_list_node(base) == 0) {
        base = initialize_scene_object_in_buffer(0, base, 0x27A);
        register_node(base, card_boot_render_panel_hierarchy);
    } else {
        card_boot_close_message_dialog(context->mode != 2);
        base->flags &= ~NODE_REMOVE;
        bzero(context, 0x9C8);
    }
    card_boot_initialize_dialog_draw_nodes(context, 7);
    base->sprite = context->display_data;
    context->chain = card_boot_link_message_display_entries(context->entries);
    card_boot_initialize_message_dialog_layout(context, owner, entry_index, value_0c, result);
    set_handler(base);
    return base;
}
