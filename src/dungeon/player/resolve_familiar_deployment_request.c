#include "dungeon/item.h"
#include "common.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "dungeon/player.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"


extern void *familiar_record_slots[];
#include "shared/dungeon_floor.h"

extern s32 find_actor_ring_slot_by_value(void *target_value); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

extern u8 dungeon_familiar_red_collar_label_message[];
extern u8 dungeon_familiar_blue_collar_label_message[];



typedef struct S_800956B8_2 {
    u8 pad_00[0xAC];
    void * unk_AC;
} S_800956B8_2;   /* (u8 *)arg0 + index * 4 in resolve_familiar_deployment_request */



/* Reports unavailable familiar requests or resets the selected action state and saves the familiar
   selection. */
void resolve_familiar_deployment_request(void *player_data, s32 unused_one, void *unused_two, struct DungeonItemEntry *selection_ptr)
{
    PlayerRecord *player = player_data;
    DungeonItemEntry *selection = selection_ptr;

    void *object;
    s32 index;
    void *tail_result;
    s16 result;
    s32 value;

    object = familiar_record_slots[selection->flags & 0x1F];
    if (!(((ActorRecord *)object)->flags1C & 0x20000)) {
        u8 *message;

        result = find_linked_object_slot_index(object);
                /* Retail callee sets a3 = 10 at 0x80099114 before reading it; no incoming argument. */
        message = get_unused_text_buffer();
        {
            u8 *msg3;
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
        }
        display_text_with_fullwidth_adjustment((s32)(unsigned long)message);
        return;
    }

    index = (s16)find_actor_ring_slot_by_value(object);
    if (index >= 0) {
        object = ((S_800956B8_2 *)((u8 *)player + index * 4))->unk_AC;
        if (((ActorRecord *)object)->flags14 & 0x20000000) {
            ((ActorRecord *)object)->flags1C |= 0x10000;
            begin_actor_flagged_action(object, NODE_HEADER(object)->position,
                                       NODE_HEADER(object)->sprite, object);
            return;
        }
    }

    index = (s16)find_linked_object_slot_index(object);
    {
        ActorRecord *st;

        if (index >= 0) {
            void *tail_selected;
            tail_selected = ((S_800956B8_2 *)((u8 *)player + index * 4))->unk_AC;
            st = tail_selected;
            st->action_id = 2;
        } else {
            st = player->actor.target;
            st->action_id = 2;
        }
        st->action_phase = 0;
        st->unk_8C.word = 0;
        player->pending_item_action = selection;
    }
}
