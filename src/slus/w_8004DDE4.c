#include "slus/command_slots_81554.h"
#include "engine/script.h"
#include "slus.h"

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
