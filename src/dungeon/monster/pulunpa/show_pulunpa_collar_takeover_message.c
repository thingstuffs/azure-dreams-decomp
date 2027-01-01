#include "shared/game_work.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/monster/pulunpa.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "dungeon/monster/pulunpa_action_data.h"
void show_pulunpa_collar_takeover_message(ActorRecord *actor) {
    void *text_arg;
    void *message;

    text_arg = get_unused_text_buffer();
    message = text_arg;
    text_arg = expand_text_control_codes(pulunpa_record_name_message_template, text_arg);
    text_arg = append_entity_display_text(actor, text_arg);
    text_arg = expand_text_control_codes(dungeon_pulunpa_collar_took_over_tail_message, text_arg);
    clear_byte_and_advance(text_arg);
    display_text_with_fullwidth_adjustment(message);
}
