#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/player.h"
#include "dungeon/player/category_action_handlers_data.h"
#include "dungeon/player/action_handlers_data.h"

/* Runs a banked callback and advances the object state when it completes. */
void update_category_action(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                            ActorRecord *actor) {
    DungeonItemEntry *pending_item;
    u8 state;
    u32 **callback_table;
    u32 row_index;
    u32 entry_index;
    u32 callback_entry;
    u32 bank;
    s32 (*callback)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *);

    state = player->actor.action_phase;
    if (state == PLAYER_ITEM_EFFECT_RUN || state == PLAYER_ITEM_EFFECT_RUN_AND_HOLD) {
        pending_item = player->pending_item_action;
        row_index = pending_item->kind - 1;
        entry_index = pending_item->subtype - 1;
        callback_table = dungeon_category_action_handlers;
        callback_entry = callback_table[row_index][entry_index];
        bank = callback_entry >> ITEM_HANDLER_BANK_SHIFT;
        callback = (s32(*)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *))(
            (callback_entry & ITEM_HANDLER_ADDRESS_MASK) | PSX_KSEG0_BASE);
        if (bank != 0) {
            noop_bank_selector(--bank);
        }
        if (callback(ITEM_TARGET_RESUMED(actor), pending_item, ITEM_ACTION_RESUMED, NULL) != 0) {
            player->pending_item_action = NULL;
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
