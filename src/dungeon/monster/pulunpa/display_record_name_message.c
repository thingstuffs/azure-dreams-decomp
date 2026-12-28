#include "shared/game_work.h"
#include "dungeon/system.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/monster/pulunpa.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "dungeon/monster/pulunpa_action_data.h"
/* Builds and displays a message containing the record's name between fixed text. */
void show_pulunpa_collar_takeover_message(ActorRecord *actor)
{
    void *text_arg;
    void *message;
    u8 *cursor;

    text_arg = get_unused_text_buffer();
    message = text_arg;
    cursor = expand_text_control_codes(pulunpa_record_name_message_template, message);
    text_arg = actor;
    clear_byte_and_advance(expand_text_control_codes(dungeon_pulunpa_collar_took_over_tail_message, append_entity_display_text(text_arg, cursor)));
    display_text_with_fullwidth_adjustment(message);
}
