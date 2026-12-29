#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

/* Prefix the supplied message with the entity text and display the buffer. */
void display_message_after_actor_name(ActorRecord *actor, const u8 *message)
{
    void *message_start;
    void *text_cursor;
    void *text_end;
    text_end = append_entity_display_text(actor, text_cursor = get_unused_text_buffer());
    message_start = text_cursor;
    text_cursor = text_end;
    clear_byte_and_advance(expand_text_control_codes(message, text_cursor));
    display_text_with_fullwidth_adjustment(message_start);
}
