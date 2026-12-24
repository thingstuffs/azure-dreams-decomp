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

static s32 message_output_control_word = 0;
static s32 message_handler_mode = 0;
static s32 message_command_write_index = 0;
static s32 message_command_start_index = 0;

/*
   * script_message_command_words has thirty-two entries. Registration advances
   * message_command_write_index, which reset_message_command_queue clears along with
   * message_command_start_index. A null text registers script_message_default_record, the
   * one-byte command that restores the caller's script cursor.
   */

/* Registers the text or its fallback in the next slot and advances the slot counter. */
void register_message_command_object(const char *text)
{
    const char *registered_ptr = text;
    if (registered_ptr == 0) {
        registered_ptr = script_message_default_record;
    }
    script_message_command_words[message_command_write_index++] = (s32)registered_ptr;
}

/* Store the global value. */
void set_message_mode(int value)
{
    message_handler_mode = value;
}

/* Calls the selected mode handler with the shared work buffer. */
void call_message_mode_handler(void)
{
    message_mode_handlers[message_handler_mode](message_mode_work_buffer);
}

/* Build a command sequence with a header and terminator, then submit it. */
void submit_script_with_registered_context(const char *text)
{
    s32 submit_index;
    s32 entry_value;
    s32 header_index;
    s32 buffer_value;
    s32 write_index;

    write_index = message_command_write_index & 0xF;
    entry_value = write_index;
    buffer_value = 0x15080707;
    message_command_write_index = write_index;
    message_command_start_index = entry_value;
    header_index = write_index;
    entry_value = buffer_value;
    script_message_command_words[write_index] = entry_value;
    message_command_write_index = header_index + 1;
    register_message_command_object(text);

    buffer_value = message_command_write_index;
    write_index = buffer_value;
    entry_value = write_index;
    script_message_command_words[entry_value] = 0x23;
    buffer_value = write_index + 1;
    message_command_write_index = buffer_value;
    submit_index = message_command_start_index;
    set_script_record_buffer(&script_message_command_words[submit_index]);
}

/* Clear both global values. */
void reset_message_command_queue(void)
{
    message_command_write_index = 0;
    message_command_start_index = 0;
}

/* Invoke clear_resident_bitmap_bit with mode two. */
void clear_win_sw0_resident_bit(void) {
    clear_resident_bitmap_bit(sn_win_sw0);
}

/* Build and submit a command buffer using the supplied data. */
void build_object_registration_script(const char *text)
{
    message_command_write_index &= 0xF;
    message_command_start_index = message_command_write_index;
    script_message_command_words[message_command_write_index++] = 0x15080707;
    register_message_command_object(text);
    script_message_command_words[message_command_write_index++] = 0x20C11;
    script_message_command_words[message_command_write_index++] = 1;
    set_script_record_buffer(&script_message_command_words[message_command_start_index]);
}

/* Builds and dispatches a message with control codes and two embedded addresses. */
void dispatch_control_coded_message(char *message)
{
    char *cursor;
    u32 address;
    char *buffer;

    cursor = message_conversion_buffer;
    *cursor++ = 8;
    strcpy(cursor, message);

    buffer = message_conversion_buffer;
    cursor = strrchr(buffer, 0);
    *cursor++ = 0x19;
    *cursor++ = 2;
    *cursor++ = 0x1A;

    address = (u32)message_embedded_control_words;
    cursor[1] = address >> 8;
    cursor[2] = address >> 16;
    cursor[0] = address;
    cursor[3] = address >> 24;
    cursor += 4;

    address += 4;
    cursor[1] = address >> 8;
    cursor[0] = address;
    cursor[2] = address >> 16;
    cursor[3] = address >> 24;

    message_mode_handlers[message_handler_mode](buffer);
    message_embedded_control_words[0] = 0x2300030C;
    message_embedded_control_words[1] = 0x2300040C;
}

/* Builds and dispatches a control-coded string, then resets its referenced words. */
void dispatch_control_string_with_suffix(const char *text)
{
    char *buffer;
    char *cursor;
    char *text_start;
    u32 word_addr;
    s32 *word_ptr;

    cursor = message_conversion_buffer;
    *cursor++ = 8;
    strcpy(cursor, text);
    text_start = cursor;
    strcat(text_start, message_appended_suffix);
    buffer = message_conversion_buffer;
    cursor = strrchr(buffer, 0);
    *cursor = 0x19;
    cursor++;
    *cursor = 2;
    cursor = cursor - (-1);
    *cursor = 0x1A;
    cursor++;
    word_ptr = &message_primary_output_control_word;
    word_addr = (u32)word_ptr;
    cursor[1] = word_addr >> 8;
    cursor[2] = word_addr >> 16;
    cursor[0] = word_addr;
    cursor[3] = word_addr >> 24;
    cursor += 4;
    word_ptr = &message_output_control_word;
    word_addr = (u32)word_ptr;
    cursor[1] = word_addr >> 8;
    cursor[2] = word_addr >> 16;
    cursor[0] = word_addr;
    cursor[3] = word_addr >> 24;
    message_mode_handlers[message_handler_mode](buffer);
    word_ptr[-1] = 0x2300030C;
    message_output_control_word = 0x2300040C;
}

/* Processes the first passing slot check among 3, 4, and 5, returning 1, 2, or 3, or 0 if none pass. */
int poll_window_switch_flags(void) {
    int slot_result = 0;
    if (test_resident_bitmap_bit(sn_win_sw1)) {
        clear_resident_bitmap_bit(sn_win_sw1);
        slot_result = 1;
    } else {
        if (test_resident_bitmap_bit(sn_win_sw2)) {
            clear_resident_bitmap_bit(sn_win_sw2);
            slot_result = 2;
        } else {
            if (test_resident_bitmap_bit(sn_win_sw3)) {
                clear_resident_bitmap_bit(sn_win_sw3);
                slot_result = 3;
            }
        }
    }
    return slot_result;
}

/* Marks the current registration slot, advances the slot counter, and calls two helpers. */
void enqueue_script_message_command(void)
{
    s32 slot_index;
    s32 *slot;

    slot_index = message_command_write_index & 0xF;
    slot = &script_message_command_words[slot_index];
    message_command_write_index = slot_index;
    message_command_start_index = slot_index;
    *slot = 1;
    message_command_write_index = slot_index + 1;
    set_script_record_buffer(slot);
    flag_script_list_nonempty();
}
