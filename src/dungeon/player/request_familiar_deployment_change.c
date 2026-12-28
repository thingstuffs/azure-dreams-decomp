#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "dungeon/player.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "dungeon/player/familiar_record.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"

/* Ask to call out or recall the familiar of a collar: return 1, mostly with the reason shown, if refused, else start
 * the change and return 0. */
s32 request_familiar_deployment_change(PlayerRecord *actor_arg, ObjectPosition *position, SpriteFrameState *display, DungeonItemEntry *item, s32 slot) {
    PlayerRecord *player = actor_arg;
    s16 out_a;
    s16 out_b;
    s16 kind;
    void *text;
    u8 bits;
    void *msg;
    void *call_result;
    void *hdr;

    player->actor.creature.action_param = slot;
    if (reject_forbidden_familiar_recall(0) == 0) {
        if (player->familiar_slot_state[(s16)slot] == 2) {
            display_formatted_context_message(dungeon_familiar_collar_holder_blocks_takeout_message);
            return 1;
        }
        if (player->familiar_items[player->actor.creature.action_param] == item) {
            if (!(player->actor.tail.player.familiars[player->actor.creature.action_param]->creature.state_flags & ACTOR_PLAYER_AWARE)) {
                /* Format the selected outcome, then terminate the message. */
                msg = get_unused_text_buffer();
                text = expand_text_control_codes(dungeon_familiar_lost_request_first_lead_message, msg);
                if (player->actor.creature.action_param != 0) {
                    hdr = dungeon_familiar_blue_collar_label_message;
                } else {
                    hdr = dungeon_familiar_red_collar_label_message;
                }
                text = expand_text_control_codes(hdr, text);
                call_result = expand_text_control_codes(dungeon_familiar_lost_request_first_tail_message, text - 3);
                clear_byte_and_advance(call_result);
                goto finish;
            } else {
                clear_player_linked_action_flags();
                selected_item_record_alias.subject.item = NULL;
                begin_familiar_deployment_change(&player->actor, position, display, 0, 0);
                player->actor.creature.target = NULL;
            }
        } else {
            kind = check_familiar_deployment_placement(player, position, display, &out_a, &out_b, item);
            if (kind != 0) {
                msg = get_unused_text_buffer();
                if (kind == 1) {
                    kind = item->flags & FAMILIAR_RECORD_MASK;
                    text = expand_text_control_codes(dungeon_familiar_no_place_lead_message, msg);
                    text = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text);
                    call_result = append_entity_display_text(familiar_record_slots[kind], text);
                    text = expand_text_control_codes(dungeon_familiar_no_place_period_message, call_result);
                } else if (kind == 2) {
                    text = expand_text_control_codes(dungeon_familiar_lost_request_second_lead_message, msg);
                    if ((s16)slot != 0)
                        hdr = dungeon_familiar_blue_collar_label_message;
                    else
                        hdr = dungeon_familiar_red_collar_label_message;
                    text = expand_text_control_codes(hdr, text);
                    text = expand_text_control_codes(dungeon_familiar_lost_request_second_tail_message, text - 3);
                } else {
                    bits = item->flags & FAMILIAR_RECORD_MASK;
                    call_result = append_entity_display_text(familiar_record_slots[bits], msg);
                    text = expand_text_control_codes(dungeon_familiar_fainted_cannot_take_out_tail_message, call_result);
                }

                /* The three outcomes share the termination and display tail. */
                clear_byte_and_advance(text);
finish:
                display_text_with_fullwidth_adjustment(msg);
                play_sound_if_enabled(AUDIO_REFUSED);
                return 1;
            }
            player->wait_object = NULL;
            selected_item_record_alias.subject.item = item;
            begin_familiar_deployment_change(&player->actor, position, display, out_a, out_b);
            clear_player_linked_action_flags();
        }
        return 0;
    }
    return 1;
}
