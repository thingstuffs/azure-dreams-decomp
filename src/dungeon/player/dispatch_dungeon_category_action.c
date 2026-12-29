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



/* Dispatches an action handler after processing special cases and updating dungeon state. */
s32 dispatch_dungeon_category_action(ActorRecord *actor, DungeonItemEntry *action, s16 dispatch_mode,
    struct DroppedObjectMotionBody *handler_param) {
    s32 action_index;
    s32 type_index;
    u32 handler_entry;
    u32 handler_tag;
    s16 result;
    SpriteFrameState *sprite;
    s32 (*handler)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *);

    if (action->kind == ITEM_KIND_EGG) {
        if (dispatch_mode != ITEM_ACTION_ON_FAMILIAR) {
            /* The egg effect copies the entry as one word.
             * Retail returns the effect's node address from this path (the call's result is still in the
             * return register), so callers that test the result with >= 0 read it as failure. */
            return (s32)create_egg_bomb_effect(actor, action, dispatch_mode);
        }
    }
    type_index = action->kind - 1;
    action_index = action->subtype - 1;
    if (action->kind == ITEM_KIND_TRAP) {
        sprite = NODE_HEADER(actor)->sprite;
        result = find_entry_at_tile_coordinates(sprite->tile_x, sprite->tile_y,
            actor->creature.ground_height);
        if (result < 0) {
            return -1;
        }
        return run_floor_trap_effect(floor_objects[result].subtype, actor, result, 1);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    handler_entry = dungeon_category_action_handlers[type_index][action_index];
    handler_tag = handler_entry >> 0x18;
    handler = (s32 (*)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *))
        ((handler_entry & 0xFFFFFF) | 0x80000000);
    if (handler_tag != 0) {
        bank_selector_no_op(handler_tag - 1);
    }
    if (dispatch_mode != ITEM_ACTION_ON_FAMILIAR) {
        if (selected_item_record_alias.secondary_item == NULL) {
            result = get_item_slot_number(action);
            if (result != 0x15) {
                if (result == 0x16) {
                    CLEAR_ITEM_ENTRY(((PlayerRecord *)dungeon_player_actor)->selected_floor_entry);
                } else {
                    clear_player_linked_action_flags();
                }
            }
        }
    }
    if (dispatch_mode == ITEM_ACTION_ON_FAMILIAR) {
        advance_party_turn_fractions(dungeon_player_actor->creature.next_actor_header);
        advance_non_party_turn_fractions(dungeon_player_actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    }
    return handler(actor, action, dispatch_mode, handler_param);
}
