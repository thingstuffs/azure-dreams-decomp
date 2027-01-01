/* Message commands: registration, submission as a script, output mode and dispatch of text with embedded control words. */
#include "slus/command_slots_81554.h"
#include "common.h"
#include "engine/object.h"
#include "engine/runtime.h"
#include "engine/script.h"
#include "script_symbols.h"
#include "sdk/libc.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/message_mode_81550.h"

#define MESSAGE_SCRIPT_START_MASK 0xF

static s32 message_output_control_word = 0;
static s32 message_handler_mode = MESSAGE_MODE_EXIT_PROMPT;
static s32 message_command_write_index = 0;
static s32 message_command_start_index = 0;

/*
   * script_message_command_words has thirty-two entries. Registration advances
   * message_command_write_index, which reset_message_command_queue clears along with
   * message_command_start_index. A null text registers script_message_default_record, the
   * one-byte command that restores the caller's script cursor.
   */

void append_message_text_pointer(const char *text) {
    const char *registered_ptr = text;
    if (registered_ptr == NULL) {
        registered_ptr = script_message_default_record;
    }
    script_message_command_words[message_command_write_index++].text = registered_ptr;
}

/* Store the global value. */
void set_message_mode(int value) {
    message_handler_mode = value;
}

/* Calls the selected mode handler with the shared work buffer. */
void call_message_mode_handler(void) {
    message_mode_handlers[message_handler_mode](message_mode_work_buffer);
}

/* Build a command sequence with a header and terminator, then submit it. */
void submit_script_with_registered_context(const char *text) {
    s32 submit_index;
    s32 start_index;
    s32 command_word;
    s32 park_index;
    s32 header_index;
    s32 packed_opcodes;
    s32 next_index;
    s32 write_index;

    write_index = message_command_write_index & MESSAGE_SCRIPT_START_MASK;
    start_index = write_index;
    packed_opcodes = SCRIPT_BYTES(SCRIPT_OP_NOP_07, SCRIPT_OP_NOP_07, SCRIPT_OP_CLEAR_TEXT_WINDOW, SCRIPT_OP_CALL);
    message_command_write_index = write_index;
    message_command_start_index = start_index;
    header_index = write_index;
    command_word = packed_opcodes;
    script_message_command_words[write_index].packed_script_bytes = command_word;
    message_command_write_index = header_index + 1;
    append_message_text_pointer(text);

    next_index = message_command_write_index;
    write_index = next_index;
    park_index = write_index;
    script_message_command_words[park_index].packed_script_bytes = SCRIPT_OP_PARK;
    next_index = write_index + 1;
    message_command_write_index = next_index;
    submit_index = message_command_start_index;
    set_script_record_buffer(script_message_command_words[submit_index].bytes);
}

/* Clear both global values. */
void reset_message_command_queue(void) {
    message_command_write_index = 0;
    message_command_start_index = 0;
}

void clear_win_sw0_resident_bit(void) {
    clear_resident_bitmap_bit(sn_win_sw0);
}

/* Submit a script that clears the text window, displays the message and waits for a button press. */
void show_message_and_wait_button(const char *text) {
    message_command_write_index &= MESSAGE_SCRIPT_START_MASK;
    message_command_start_index = message_command_write_index;
    script_message_command_words[message_command_write_index++].packed_script_bytes =
        SCRIPT_BYTES(SCRIPT_OP_NOP_07, SCRIPT_OP_NOP_07, SCRIPT_OP_CLEAR_TEXT_WINDOW, SCRIPT_OP_CALL);
    append_message_text_pointer(text);
    script_message_command_words[message_command_write_index++].packed_script_bytes =
        SCRIPT_BYTES(SCRIPT_OP_WAIT_BUTTON, SCRIPT_OP_SET_FLAG, sn_win_sw0, 0);
    script_message_command_words[message_command_write_index++].packed_script_bytes = SCRIPT_OP_END_MESSAGE;
    set_script_record_buffer(script_message_command_words[message_command_start_index].bytes);
}

/* Shows a message with a choice of two answers; an answer sets sn_win_sw1 or sn_win_sw2. */
void dispatch_two_choice_message(char *message) {
    char *cursor;
    u32 choice_target;
    u8 *choice_script;

    cursor = message_conversion_buffer;
    *cursor++ = SCRIPT_OP_CLEAR_TEXT_WINDOW;
    strcpy(cursor, message);

    choice_script = message_conversion_buffer;
    cursor = strrchr(choice_script, 0);
    *cursor++ = SCRIPT_OP_CHOICE_MENU;
    *cursor++ = 2;
    *cursor++ = SCRIPT_OP_JUMP_BY_CHOICE;

    choice_target = (u32)message_embedded_control_words;
    cursor[1] = choice_target >> 8;
    cursor[2] = choice_target >> 16;
    cursor[0] = choice_target;
    cursor[3] = choice_target >> 24;
    cursor += SCRIPT_CHOICE_ADDRESS_BYTES;

    choice_target += 4;
    cursor[1] = choice_target >> 8;
    cursor[0] = choice_target;
    cursor[2] = choice_target >> 16;
    cursor[3] = choice_target >> 24;

    message_mode_handlers[message_handler_mode](choice_script);
    message_embedded_control_words[0] = SCRIPT_BYTES(SCRIPT_OP_SET_FLAG, sn_win_sw1, 0, SCRIPT_OP_PARK);
    message_embedded_control_words[1] = SCRIPT_BYTES(SCRIPT_OP_SET_FLAG, sn_win_sw2, 0, SCRIPT_OP_PARK);
}

/* Shows the text with the standard suffix as a two-choice message; the answers set sn_win_sw1 and sn_win_sw2. */
void dispatch_two_choice_message_with_suffix(const char *text) {
    u8 *choice_script;
    char *cursor;
    char *text_start;
    u32 word_addr;
    s32 *word_ptr;

    cursor = message_conversion_buffer;
    *cursor++ = SCRIPT_OP_CLEAR_TEXT_WINDOW;
    strcpy(cursor, text);
    text_start = cursor;
    strcat(text_start, message_appended_suffix);
    choice_script = message_conversion_buffer;
    cursor = strrchr(choice_script, 0);
    *cursor = SCRIPT_OP_CHOICE_MENU;
    cursor++;
    *cursor = 2;
    cursor -= -1;
    *cursor = SCRIPT_OP_JUMP_BY_CHOICE;
    cursor++;
    word_ptr = &message_primary_output_control_word;
    word_addr = (u32)word_ptr;
    cursor[1] = word_addr >> 8;
    cursor[2] = word_addr >> 16;
    cursor[0] = word_addr;
    cursor[3] = word_addr >> 24;
    cursor += SCRIPT_CHOICE_ADDRESS_BYTES;
    word_ptr = &message_output_control_word;
    word_addr = (u32)word_ptr;
    cursor[1] = word_addr >> 8;
    cursor[2] = word_addr >> 16;
    cursor[0] = word_addr;
    cursor[3] = word_addr >> 24;
    message_mode_handlers[message_handler_mode](choice_script);
    word_ptr[-1] = SCRIPT_BYTES(SCRIPT_OP_SET_FLAG, sn_win_sw1, 0, SCRIPT_OP_PARK);
    message_output_control_word = SCRIPT_BYTES(SCRIPT_OP_SET_FLAG, sn_win_sw2, 0, SCRIPT_OP_PARK);
}

/* Processes the first passing slot check among 3, 4, and 5, returning 1, 2, or 3, or 0 if none pass. */
int poll_window_switch_flags(void) {
    int slot_result = WINDOW_SWITCH_NONE;
    if (test_resident_bitmap_bit(sn_win_sw1)) {
        clear_resident_bitmap_bit(sn_win_sw1);
        slot_result = WINDOW_SWITCH_FIRST;
    } else {
        if (test_resident_bitmap_bit(sn_win_sw2)) {
            clear_resident_bitmap_bit(sn_win_sw2);
            slot_result = WINDOW_SWITCH_SECOND;
        } else {
            if (test_resident_bitmap_bit(sn_win_sw3)) {
                clear_resident_bitmap_bit(sn_win_sw3);
                slot_result = WINDOW_SWITCH_THIRD;
            }
        }
    }
    return slot_result;
}

/* Marks the current registration slot, advances the slot counter, and calls two helpers. */
void enqueue_script_message_command(void) {
    s32 slot_index;
    MessageCommandWord *slot;

    slot_index = message_command_write_index & MESSAGE_SCRIPT_START_MASK;
    slot = &script_message_command_words[slot_index];
    message_command_write_index = slot_index;
    message_command_start_index = slot_index;
    slot->packed_script_bytes = SCRIPT_OP_END_MESSAGE;
    message_command_write_index = slot_index + 1;
    set_script_record_buffer(slot->bytes);
    request_script_reset_if_objects_present();
}
