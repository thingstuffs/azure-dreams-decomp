#include "shared/item_ids.h"
/* dispatch_dungeon_category_action (dungeon overlay) -- MATCHES at gcc 2.8.1 (words_off=0).
 * s32-returning; the r<0 path does `func_80098B10(); return -1;`. gcc emits a
 * dead `j $Lepi` with the `li v0,-1` return-value setup in ITS delay slot; the
 * sibcall `jal func_80098B10` (member of config/sibcall_syms.dungeon.txt) is
 * left as jal because that delay is non-nop. maspsx LEAD-22 SHAPE C relocates
 * the `li v0,-1` into the converted `j func_80098B10` delay slot, matching
 * retail (`j 0x98b10 / li v0,-1`). Config: 2.8.1.
 */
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
    SpriteFrameState *linked_entity;
    s32 (*handler)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *);

    if (action->kind == ITEM_KIND_EGG) {
        if ((s16)dispatch_mode != 0x15) {
            /* The egg effect copies the entry as one word.
             * NOTE: Retail returns the effect's node address from this path (the call's result is still in the
             * return register), so callers that test the result with >= 0 read it as failure. */
            create_egg_bomb_effect(actor, (s32 *)action, dispatch_mode);
            return;
        }
    }
    type_index = action->kind - 1;
    action_index = action->subtype - 1;
    if (action->kind == ITEM_KIND_TRAP) {
        linked_entity = NODE_HEADER(actor)->sprite;
        result = find_entry_at_tile_coordinates(linked_entity->tile_x, linked_entity->tile_y,
            actor->ground_height);
        if (result < 0) {
            return -1;
        }
        return call_slot_handler_and_update_status(floor_objects[result].subtype, actor, result, 1);
    }
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
    handler_entry = dungeon_category_action_handlers[type_index][action_index];
    handler_tag = handler_entry >> 0x18;
    handler = (s32 (*)(ActorRecord *, DungeonItemEntry *, s16, struct DroppedObjectMotionBody *))
        ((handler_entry & 0xFFFFFF) | 0x80000000);
    if (handler_tag != 0) {
        bank_selector_no_op(handler_tag - 1);
    }
    if ((s16)dispatch_mode != 0x15) {
        if (selected_item_record_alias.secondary_item == NULL) {
            result = get_item_slot_number(action);
            if (result != 0x15) {
                if (result == 0x16) {
                    *(s32 *)((PlayerRecord *)dungeon_actor_ring_anchor)->selected_floor_entry = 0;
                } else {
                    clear_player_linked_action_flags();
                }
            }
        }
    }
    if ((s16)dispatch_mode == 0x15) {
        process_unflagged_linked_entries_alt(dungeon_actor_ring_anchor->next_actor_header);
        process_unflagged_linked_entries(dungeon_actor_ring_anchor->next_actor_header);
        g_dungeon_status.flags |= 0x812;
    }
    return handler(actor, action, dispatch_mode, handler_param);
}
