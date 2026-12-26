#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/script.h"

/* Starts the script reader on queued command words, which it reads byte by byte. */
void set_script_record_buffer(s32 *command_words) {
    set_script_text_pointer(&runtime_script_state, (u8 *)command_words);
}
