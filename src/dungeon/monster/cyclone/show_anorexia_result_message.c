#include "common.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Shows the message with the actor's name for Cyclone's anorexia: taken hold when the mode is nonzero, resisted when
 * it is zero. */
void show_anorexia_result_message(s32 inflicted, ActorRecord *actor) {
    void *message_start;

    message_start = get_unused_text_buffer();
    if (inflicted << 16) {
        clear_byte_and_advance(expand_text_control_codes(cyclone_anorexia_inflicted_suffix_text,
                                                         append_entity_display_text(actor, message_start)));
    } else {
        clear_byte_and_advance(expand_text_control_codes(
            dungeon_cyclone_exclamation_message,
            append_entity_display_text(actor,
                                       expand_text_control_codes(cyclone_anorexia_resisted_lead_text, message_start))));
    }
    display_text_with_fullwidth_adjustment(message_start);
}
