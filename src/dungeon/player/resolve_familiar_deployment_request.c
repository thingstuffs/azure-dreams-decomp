#include "dungeon/item.h"
#include "common.h"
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








/* Reports unavailable familiar requests or resets the selected action state and saves the familiar
   selection. */
void resolve_familiar_deployment_request(void *player_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, struct DungeonItemEntry *selection)
{
    ActorRecord *st;
    PlayerRecord *player = player_data;

    ActorRecord *object;
    s32 index;
    void *tail_result;
    s16 result;
    s32 value;

    object = (ActorRecord *)familiar_record_slots[selection->flags & 0x1F];
    if (!(object->flags1C & ACTOR_PLAYER_AWARE)) {
        u8 *msg3;
        u8 *message;

        result = find_linked_object_slot_index(object);
        message = get_unused_text_buffer();
        if (result >= 0) {
            u8 *msg;
            value = expand_text_control_codes(dungeon_familiar_lost_resolve_lead_message, (s32)(unsigned long)message);
            if (result != 0) {

                msg = dungeon_familiar_blue_collar_label_message;
            } else {

                msg = dungeon_familiar_red_collar_label_message;
            }
            tail_result = expand_text_control_codes(msg, value);
            msg3 = dungeon_familiar_lost_resolve_tail_message;
            value = tail_result - 3;
            value = expand_text_control_codes(msg3, value);
        } else {
            msg3 = dungeon_familiar_collar_lost_resolve_message;

            value = (s32)(unsigned long)message;
            value = expand_text_control_codes(msg3, value);
        }
        clear_byte_and_advance(value);
        display_text_with_fullwidth_adjustment((s32)(unsigned long)message);
        return;
    }

    index = (s16)find_actor_ring_slot_by_value(object);
    if (index >= 0) {
        object = player->actor.tail.player.familiars[index];
        if (object->flags14 & ACTOR_STAND_IN) {
            object->flags1C |= 0x10000;
            begin_actor_flagged_action(object, NODE_HEADER(object)->position,
                                       NODE_HEADER(object)->sprite, object);
            return;
        }
    }

    index = (s16)find_linked_object_slot_index(object);

    if (index >= 0) {
        void *tail_selected;
        tail_selected = player->actor.tail.player.familiars[index];
        st = tail_selected;
        st->action_id = ACTOR_STATE_REMOVAL;
    } else {
        st = player->actor.target;
        st->action_id = ACTOR_STATE_REMOVAL;
    }
    st->action_phase = 0;
    st->action_callback.handler = 0;
    player->pending_item_action = selection;
}
