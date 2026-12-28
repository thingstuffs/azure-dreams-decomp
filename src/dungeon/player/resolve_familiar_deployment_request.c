#include "dungeon/item.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "dungeon/player.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/actor/object.h"


#include "shared/dungeon_floor.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"








/* Handles a recall of the chosen item's familiar: without ACTOR_PLAYER_AWARE it only shows a message, else removes it
 * (a stand-in fades out). */
void try_begin_familiar_removal(void *player_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, struct DungeonItemEntry *selection)
{
    ActorRecord *st;
    PlayerRecord *player = player_data;

    ActorRecord *object;
    s32 index;
    s16 result;

    object = familiar_record_slots[selection->flags & FAMILIAR_RECORD_MASK];
    if (!(object->creature.state_flags & ACTOR_PLAYER_AWARE)) {
        u8 *message;
        u8 *text;

        result = find_player_familiar_slot(object);
        message = get_unused_text_buffer();
        if (result >= 0) {
            text = expand_text_control_codes(dungeon_familiar_lost_resolve_lead_message, message);
            text = expand_text_control_codes(result != 0 ? dungeon_familiar_blue_collar_label_message
                                                            : dungeon_familiar_red_collar_label_message, text);
            text = expand_text_control_codes(dungeon_familiar_lost_resolve_tail_message, text - 3);
        } else {
            text = expand_text_control_codes(dungeon_familiar_collar_lost_resolve_message, message);
        }
        clear_byte_and_advance(text);
        display_text_with_fullwidth_adjustment(message);
        return;
    }

    index = find_replaced_familiar_slot(object);
    if (index >= 0) {
        object = player->actor.tail.player.familiars[index];
        if (object->creature.property_flags & ACTOR_STAND_IN) {
            object->creature.state_flags |= ACTOR_UNAVAILABLE;
            begin_actor_fade_out(object, NODE_HEADER(object)->position,
                                       NODE_HEADER(object)->sprite, object);
            return;
        }
    }

    index = find_player_familiar_slot(object);

    if (index >= 0) {
        st = player->actor.tail.player.familiars[index];
        st->action_id = ACTOR_STATE_REMOVAL;
    } else {
        st = player->actor.creature.target;
        st->action_id = ACTOR_STATE_REMOVAL;
    }
    st->action_phase = 0;
    st->action_callback.handler = 0;
    player->pending_item_action = selection;
}
