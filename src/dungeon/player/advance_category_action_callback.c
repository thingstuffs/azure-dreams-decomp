#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/player/category_action_handlers_data.h"
#include "dungeon/player/action_handlers_data.h"

/* Runs a banked callback and advances the object state when it completes. */
void advance_category_action_callback(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    DungeonItemEntry *callback_data;
    u8 state;
    u32 **callback_table;
    u32 row_index;
    u32 entry_index;
    u32 callback_entry;
    u32 bank;
    s32 (*callback)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *);

    state = player->actor.action_phase;
    if (state == PLAYER_ITEM_EFFECT_RUN || state == PLAYER_ITEM_EFFECT_RUN_AND_HOLD) {
        callback_data = player->pending_item_action;
        row_index = callback_data->kind - 1;
        entry_index = callback_data->subtype - 1;
        callback_table = dungeon_category_action_handlers;
        callback_entry = callback_table[row_index][entry_index];
        bank = callback_entry >> 0x18;
        callback = (s32 (*)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *))
            ((callback_entry & 0xFFFFFF) | 0x80000000);
        if (bank != 0) {
            bank_selector_no_op(--bank);
        }
        /* The handler is re-entered with the KSEG1 alias of the actor, so its
         * `target == dungeon_player_actor` deferral test fails this time. */
        if (callback((ActorRecord *)((unsigned long)actor | 0xA0000000), callback_data, 0, 0) != 0) {
            player->pending_item_action = 0;
            player->actor.action_phase += 1;
            return;
        }
        return;
    }
    if (state == PLAYER_ITEM_EFFECT_END_TURN) {
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        restore_player_control_callback(&player->actor, actor);
    }
}
