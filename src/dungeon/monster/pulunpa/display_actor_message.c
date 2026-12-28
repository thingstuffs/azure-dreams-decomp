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
    void *original_value;
    void *current_value;
    void *adjusted_value;

    adjusted_value = append_entity_display_text(body, current_value = get_unused_text_buffer());
    original_value = current_value;
    current_value = adjusted_value;
    clear_byte_and_advance(expand_text_control_codes(dungeon_pulunpa_collar_jack_attack_message, current_value));
    display_text_with_fullwidth_adjustment(original_value);
}
