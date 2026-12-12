#include "shared/game_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/system/random.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/monster/picket.h"
extern void clear_item_slot(void *, void *); /* Unprototyped: retail call passes more arguments than the callee reads */


/* Removes a nearby or carried item and passes it to the item handler. */
DungeonItemEntry *pick_up_adjacent_item(SpriteFrameState *origin, ActorRecord *actor) {
    s32 direction_offset;
    s16 ground_slot;
    ActorRecord *target;
    DungeonItemEntry *item_ptr;

    direction_offset = ((u16)actor->facing >> 8) & 0xE;
    ground_slot = find_floor_item_at_world_position(
        (s16)(origin->tile_x + (u16)dir_step_x[direction_offset >> 1]),
        (s16)(origin->tile_y + (u16)dir_step_y[direction_offset >> 1]),
        actor->ground_height);
    if (ground_slot >= 0) {
        DungeonItemEntry *item_dest;
        DungeonItemEntry *item_slot;
        item_dest = D_8015CFE4;
        item_slot = item_dest;
        *(s32 *)item_dest = *(s32 *)&dungeon_ground_items[ground_slot];
        *(s32 *)&dungeon_ground_items[ground_slot] = 0;
        return item_slot;
    }

    target = probe_directional_neighbor(actor, origin->tile_x, origin->tile_y,
                           actor->facing);
    if (target != 0) {
        if (target == dungeon_actor_ring_anchor) {
            if (has_item_theft_protection(target, target) != 0) {
                return 0;
            }
            {
                s32 slot_index;
                u8 *page;
                u8 kind;
                s16 occupied_count;
                GameState *state;
                s32 count;
                slot_index = 0;
                count = 0;
                state = GAME_STATE;
                for (;;) {
                    if (state->item_list[slot_index] != 0) {
                        count++;
                    }
                    if (++slot_index >= 20) {
                        break;
                    }
                }
                occupied_count = count;
                if (occupied_count == 0) {
                    return 0;
                }
                count = (s32)((((generate_random_value() & 0xFFFF) % occupied_count) << 16) >> 14);
                page = (u8 *)GAME_STATE + count;
                kind = ((DungeonItemEntry *)(page + 0x248))->kind;
                if (kind == 0 || kind == 0x13) {
                    return 0;
                }
                if (((DungeonItemEntry *)(page + 0x248))->flags & 0x20) {
                    return 0;
                }
                {
                    s32 item_data;
                    DungeonItemEntry *item_dest;

                    item_ptr = (DungeonItemEntry *)(count + (u8 *)GAME_STATE->items);
                    item_data = *(s32 *)item_ptr;
                    item_dest = D_8015CFE4;
                    *(s32 *)item_dest = item_data;

                    clear_item_slot(item_ptr, page);
                    return item_dest;
                }
            }
        }
        if (target->carried_item.kind == 0) {
            return 0;
        }
        if (target->carried_item.flags & 0x20) {
            return 0;
        }
        {
            DungeonItemEntry *item_dest;
            DungeonItemEntry *item_slot;
            s32 item_data;

            item_dest = D_8015CFE4;

            item_data = *(s32 *)&target->carried_item;
            item_slot = item_dest;
            *(s32 *)item_dest = item_data;

            *(s32 *)&target->carried_item = 0;
            return item_slot;
        }
    }
    return 0;
}
