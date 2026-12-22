#include "slus/command_slots_81554.h"
#include "slus.h"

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
