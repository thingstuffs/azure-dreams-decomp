#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/category_action_handlers_data.h"
#include "dungeon/level.h"
#include "dungeon/effect/object.h"

/* Handle egg bombs and floor traps directly. Otherwise count a pending action and call the item's kind and subtype
 * handler. */
s32 dispatch_dungeon_category_action(ActorRecord *actor, DungeonItemEntry *item, s16 dispatch_mode,
                                     struct DroppedObjectMotionBody *thrown) {
    s32 action_index;
    s32 type_index;
    u32 handler_entry;
    u32 handler_tag;
    s16 trap_index;
    s16 item_slot;
    SpriteFrameState *sprite;
    s32 (*handler)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *);

    if (item->kind == ITEM_KIND_EGG) {
        if (dispatch_mode != ITEM_ACTION_ON_FAMILIAR) {
            /* The egg effect copies the entry as one word.
             * Retail returns the effect's node address from this path (the call's result is still in the
             * return register), so callers that test the result with >= 0 read it as failure. */
            return (s32)create_egg_bomb_effect(actor, item, dispatch_mode);
        }
    }
    type_index = item->kind - 1;
    action_index = item->subtype - 1;
    if (item->kind == ITEM_KIND_TRAP) {
        sprite = NODE_HEADER(actor)->sprite;
        trap_index = find_floor_object_at_tile_and_height(sprite->tile_x, sprite->tile_y,
                                                          actor->creature.ground_height);
        if (trap_index < 0) {
            return -1;
        }
        return run_floor_trap_effect(floor_objects[trap_index].subtype, actor, trap_index, TRAP_TRIGGER_BY_ITEM);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    handler_entry = dungeon_category_action_handlers[type_index][action_index];
    handler_tag = handler_entry >> ITEM_HANDLER_BANK_SHIFT;
    handler = (s32(*)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *))(
        (handler_entry & ITEM_HANDLER_ADDRESS_MASK) | PSX_KSEG0_BASE);
    if (handler_tag != 0) {
        noop_bank_selector(handler_tag - 1);
    }
    if (dispatch_mode != ITEM_ACTION_ON_FAMILIAR) {
        if (selected_item_record_alias.secondary_item == NULL) {
            item_slot = get_item_slot_number(item);
            if (item_slot != ITEM_SLOT_HELD) {
                if (item_slot == ITEM_SLOT_TEMPORARY) {
                    CLEAR_ITEM_ENTRY(dungeon_player_actor->selected_floor_entry);
                } else {
                    clear_player_linked_action_flags();
                }
            }
        }
    }
    if (dispatch_mode == ITEM_ACTION_ON_FAMILIAR) {
        advance_party_turn_fractions(dungeon_player_actor->actor.creature.next_actor_header);
        advance_non_party_turn_fractions(dungeon_player_actor->actor.creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    }
    return handler(actor, item, dispatch_mode, thrown);
}
