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

/* After movement, claim the action slot, reveal the trap if allowed and run it. When it ends or disappears, free
 * the slot, decrement the pending count and clear the player step. */
void update_player_trap_trigger(PlayerRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite,
                                ActorRecord *target) {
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
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (try_claim_dungeon_action_slot(target) != 0) {
            return;
        }
        tab = floor_objects;
        entry = &tab[actor->trap_index];
        if (entry->subtype == 0) {
            restore_player_control_callback(&actor->actor, target);
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.trap_counts.pending_trap_count--;
            g_dungeon_status.flags &= ~TURN_PLAYER_STEP;
            return;
        }
        if (!(entry->flags & TRAP_STAYS_HIDDEN)) {

            u8 *cursor;
            u8 *buffer_start;
            u8 *patch_pos;
            u8 *entry_pos;
            cursor = get_unused_text_buffer();
            buffer_start = cursor;
            cursor = append_article_a_and_two_sevens(
                expand_text_control_codes(dungeon_trap_stepped_on_lead_message,
                                          write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, cursor)));
            patch_pos = cursor - 2;
            cursor = expand_text_control_codes(dungeon_trap_stepped_on_mid_text, cursor);
            entry_pos = cursor;
            cursor = append_item_name_with_value(&floor_objects[actor->trap_index], entry_pos);
            append_article_n_before_fullwidth_vowel(patch_pos, entry_pos);
            clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
                dungeon_trap_stepped_on_tail_message, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, cursor))));
            display_text_with_fullwidth_adjustment(buffer_start);
        }
        actor->actor.action_phase++;
        reveal_triggered_trap(actor, position, sprite, target);
    }
    if (floor_objects[actor->trap_index].subtype == 0) {
        restore_player_control_callback(&actor->actor, target);
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.trap_counts.pending_trap_count--;
        g_dungeon_status.flags &= ~TURN_PLAYER_STEP;
        return;
    } else {
        s16 result = run_floor_trap_effect(floor_objects[actor->trap_index].subtype, target, actor->trap_index,
                                           TRAP_TRIGGER_BY_STEP);
        if (result != TRAP_RESULT_PENDING) {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.trap_counts.pending_trap_count--;
            g_dungeon_status.flags &= ~TURN_PLAYER_STEP;
            if (result > 0) {
                restore_player_control_callback(&actor->actor, target);
            }
            actor->actor.action_phase++;
        }
    }
}
