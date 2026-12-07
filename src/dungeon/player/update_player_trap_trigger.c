#include "dungeon/item/message/text.h"
#include "dungeon/item/message.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item/state.h"
#include "dungeon/player.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/player/object/action_state.h"

#include "shared/dungeon_floor.h"
extern u8 dungeon_trap_stepped_on_mid_text[];

/* Advance the actor's entry action and clear pending state when it finishes. */
void update_player_trap_trigger(PlayerRecord *actor, ObjectPosition *context_a, struct SpriteFrameState *context_b, ActorRecord *target) {
    DungeonItemEntry *entry;
    DungeonItemEntry *tab;
    int state = actor->actor.action_phase;
    if (state != 1) {
        if (state >= 2) {
            return;
        }
        if (state != 0) {
            return;
        }
        if (g_dungeon_status.flags & 0x1000) {
            return;
        }
        if ((s16) try_claim_dungeon_action_slot(target) != 0) {
            return;
        }
        tab = floor_objects;
        entry = &tab[actor->trap_index];
        if (entry->subtype == 0) {
            restore_player_control_callback(actor, target);
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.trap_counts.parts.pending_trap_count--;
            g_dungeon_status.flags &= 0xFFF7;
            return;
        }
        if (!(entry->flags & 0x40)) {

            void *cursor;
            void *buffer_start;
            u8 *patch_pos;
            u8 *entry_pos;
            cursor = get_unused_text_buffer();
            buffer_start = cursor;
            cursor = append_value_seven_suffix(expand_text_control_codes(dungeon_trap_stepped_on_lead_message, write_text_byte_and_advance(8, cursor)));
            patch_pos = (u8 *)(cursor - 2);
            cursor = expand_text_control_codes(dungeon_trap_stepped_on_mid_text, cursor);
            entry_pos = (u8 *)cursor;
            cursor = append_item_name_with_value(&floor_objects[actor->trap_index], entry_pos);
            copy_fullwidth_vowel_bytes(patch_pos, entry_pos);
            clear_byte_and_advance(write_status_prefix_bytes(expand_text_control_codes(dungeon_trap_stepped_on_tail_message, write_text_byte_and_advance(10, cursor))));
            display_text_with_fullwidth_adjustment(buffer_start);
        }
        actor->actor.action_phase++;
        reveal_triggered_trap(actor, context_a, context_b, target);
    }
    if (floor_objects[actor->trap_index].subtype == 0) {
        restore_player_control_callback(actor, target);
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.trap_counts.parts.pending_trap_count--;
        g_dungeon_status.flags &= 0xFFF7;
        return;
    } else {
        s16 result = (s16) call_slot_handler_and_update_status(floor_objects[actor->trap_index].subtype, target, actor->trap_index, 0);
        if (result != 0) {
            g_dungeon_status.active_actor = 0;
            g_dungeon_status.trap_counts.parts.pending_trap_count--;
            g_dungeon_status.flags &= 0xFFF7;
            if (result > 0) {
                restore_player_control_callback(actor, target);
            }
            actor->actor.action_phase++;
        }
    }
}
