#include "dungeon/item/message.h"
#include "dungeon/data.h"
#include "engine/message/data.h"
#include "engine/message.h"
#include "engine/script/vm.h"


/* Cycle through the six buffers, skipping addresses queued in variables 10 through 14. */
void *get_unused_text_buffer(void) {
    s32 buffer_index;
    s32 entry_index;
    void *buffer;

    buffer_index = battle_message_buffer_cursor[0] = (battle_message_buffer_cursor[0] + 1) % 6;
    buffer = (buffer_index * 0x138) + battle_message_buffers;
    for (entry_index = 10; entry_index < 15; entry_index++) {
        if (script_address_from_word(runtime_script_state.script_data.variables[entry_index]) == buffer) {
            return get_unused_text_buffer();
        }
    }
    return buffer;
}
