#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

/* Expand the supplied text into a free buffer and display the result. */
void display_formatted_context_message(const u8 *message) {
    void *message_start;
    void *cursor;

    message_start = get_unused_text_buffer();
    cursor = expand_text_control_codes(message, message_start);
    clear_byte_and_advance(cursor);
    display_text_with_fullwidth_adjustment(message_start);
}
