#include "common.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/*
 * Appends the entity name and expanded dungeon_pulunpa_collar_jack_attack_message message to an unused text buffer, terminates it,
 * and displays it with fullwidth adjustment.
 */
void show_collar_jack_attack_message(ActorRecord *body) {
    void *message_start;
    void *text_cursor;
    void *text_end;

    text_end = append_entity_display_text(body, text_cursor = get_unused_text_buffer());
    message_start = text_cursor;
    text_cursor = text_end;
    clear_byte_and_advance(expand_text_control_codes(dungeon_pulunpa_collar_jack_attack_message, text_cursor));
    display_text_with_fullwidth_adjustment(message_start);
}
