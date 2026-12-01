#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "m2c_compat.h"
#include "dungeon/player.h"
#include "dungeon/system.h"

typedef struct S_80094270_4 {
    u8 pad_00[0xAC];
    void * unk_AC;
} S_80094270_4;

/* cfail-repair: tf7-phase1-cache-v3 */
extern void *familiar_record_slots[];
s16 check_familiar_deployment_placement(); /* extern */
extern u8 dungeon_familiar_red_collar_label_message[15];
extern u8 dungeon_familiar_blue_collar_label_message[16];
#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Use or equip the item in the given slot: build the result message for the outcome, or fall through to the failure path. */
s32 request_familiar_deployment_change(void *actor_arg, s32 context, void *display, DungeonItemEntry *item, s32 slot) {
    PlayerRecord *player = actor_arg;
    s16 out_a;
    s16 out_b;
    s16 kind;
    void *text;
    u8 bits;
    void *msg;
    void *call_result;
    FamiliarItemSlotView *entry;
    void *hdr;

    player->actor.unk_8A = (s16) slot;
    if (reject_forbidden_familiar_recall(0) == 0) {
        if (player->familiar_slot_state[(s16)slot] == 2) {
            display_formatted_context_message(&dungeon_familiar_collar_holder_blocks_takeout_message);
            return 1;
        }
        entry = (void *) ((player->actor.unk_8A * 4) + (unsigned long)player);
        if ((unsigned long)entry->item_address == (unsigned long)item) {
            if (!(((ActorRecord *)(((S_80094270_4 *)entry)->unk_AC))->flags1C & 0x20000)) {
                /* Format the selected outcome, then terminate the message. */
                msg = get_unused_text_buffer();
                text = expand_text_control_codes(dungeon_familiar_lost_request_first_lead_message, msg);
                if (player->actor.unk_8A != 0) {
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
                reference_tile_object.selected_item = 0;
                begin_familiar_deployment_change(&player->actor, context, display, 0, 0);
                player->actor.target = NULL;
            }
        } else {
            kind = check_familiar_deployment_placement(player, context, display, &out_a, &out_b, item);
            if (kind != 0) {
                msg = get_unused_text_buffer();
                if (kind == 1) {
                    kind = item->unk_03 & 0x1F;
                    text = expand_text_control_codes(dungeon_familiar_no_place_lead_message, msg);
                    text = write_text_byte_and_advance(0xA, text);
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
                    bits = item->unk_03 & 0x1F;
                    call_result = append_entity_display_text(familiar_record_slots[bits], msg);
                    text = expand_text_control_codes(dungeon_familiar_fainted_cannot_take_out_tail_message, call_result);
                }

                /* The three outcomes share the termination and display tail. */
                clear_byte_and_advance(text);
finish:
                display_text_with_fullwidth_adjustment(msg);
                play_sound_if_enabled(0x506);
                return 1;
            }
            player->wait_object = NULL;
            reference_tile_object.selected_item = (s32)(unsigned long)item;
            begin_familiar_deployment_change(&player->actor, context, display, out_a, (s32) out_b);
            clear_player_linked_action_flags();
        }
        return 0;
    }
    return 1;
}
