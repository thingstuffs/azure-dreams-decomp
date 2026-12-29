#include "engine/message/data.h"
#include "engine/object.h"
#include "engine/script.h"

/* Starts the script reader on a row of queued commands. */
void set_script_record_buffer(u8 *commands) {
    set_script_text_pointer(&runtime_script_state, commands);
}
