#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/system.h"

/* Prefix the supplied message with the entity text and display the buffer. */
void adjust_source_value_and_finalize(ActorRecord *actor, const void *message)
{
    const u8 *source_copy;
    void *original_value;
    void *current_value;
    void *adjusted_value;
    adjusted_value = append_entity_display_text(actor, current_value = get_unused_text_buffer());
    original_value = current_value;
    current_value = adjusted_value;
    clear_byte_and_advance(expand_text_control_codes(source_copy = message, current_value));
    display_text_with_fullwidth_adjustment(original_value);
}
