#include "shared/game_state.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "dungeon/system/random.h"
#include "shared/dir_step.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "shared/entity.h"
#include "dungeon/monster/picket.h"
#include "dungeon/data.h"

#include "dungeon/player/state/clear_slot_and_update_linked_state_api.h"
#include "dungeon/player/state.h"
#include "shared/direction.h"
#include "shared/item_ids.h"



/* Moves an eligible item from a nearby slot or target into the shared item slot. */
DungeonItemEntry *move_eligible_item(SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction = FACING_DIRECTION(actor->facing);
    s16 ground_index;
    ActorRecord *target;
    DungeonItemEntry *item;
    s32 count;
    s32 i;

    ground_index = find_floor_item_at_world_position(sprite->tile_x + dir_step_x[direction],
                                                     sprite->tile_y + dir_step_y[direction],
                                                     actor->ground_height);
    if (ground_index >= 0) {
        *(s32 *)picket_slot_d_item_result = *(s32 *)&dungeon_ground_items[ground_index];
        *(s32 *)&dungeon_ground_items[ground_index] = 0;
        return picket_slot_d_item_result;
    }
    target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->facing);
    if (target != NULL) {
        if (target == dungeon_actor_ring_anchor) {
            if (has_item_theft_protection(target, target) != 0) {
                return 0;
            }
            for (i = 0, count = 0; i < 20; i++) {
                if (GAME_STATE->item_list[i] != NULL) {
                    count++;
                }
            }
            if ((s16)count == 0) {
                return 0;
            }
            count = (s16)((generate_random_value() & 0xFFFF) % (s16)count);
            if (GAME_STATE->items[count].kind == 0 || GAME_STATE->items[count].kind == ITEM_KIND_FAMILIAR) {
                return 0;
            }
            if (GAME_STATE->items[count].flags & ITEM_IN_USE) {
                return 0;
            }
            item = &GAME_STATE->items[count];
            *(s32 *)picket_slot_d_item_result = *(s32 *)item;
            clear_item_slot(item);
            return picket_slot_d_item_result;
        }
        if (target->carried_item.kind == 0) {
            return 0;
        }
        if (target->carried_item.flags & ITEM_IN_USE) {
            return 0;
        }
        *(s32 *)picket_slot_d_item_result = *(s32 *)&target->carried_item;
        *(s32 *)&target->carried_item = 0;
        return picket_slot_d_item_result;
    }
    return 0;
}
