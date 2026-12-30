#include "shared/game_state.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/dir_step.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket.h"
#include "shared/direction.h"
#include "shared/item_ids.h"

/* Takes the floor item ahead, or one from the actor ahead; theft protection guards only the player's items. Returns the
 * item taken, or 0.
 */
DungeonItemEntry *take_item_from_tile_ahead_or_neighbor(SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction = FACING_DIRECTION(actor->creature.facing);
    s16 ground_index;
    ActorRecord *target;
    DungeonItemEntry *item;
    s32 count_or_index;
    s32 i;

    ground_index = find_floor_item_at_tile_and_height(sprite->tile_x + dir_step_x[direction],
                                                      sprite->tile_y + dir_step_y[direction],
                                                      actor->creature.ground_height);
    if (ground_index >= 0) {
        *(s32 *)&picket_item_result = *(s32 *)&dungeon_ground_items[ground_index];
        CLEAR_ITEM_ENTRY(&dungeon_ground_items[ground_index]);
        return &picket_item_result;
    }
    target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (target != NULL) {
        if (target == &dungeon_player_actor->actor) {
            if (has_item_theft_protection(target, target) != 0) {
                return NULL;
            }
            for (i = 0, count_or_index = 0; i < CARRIED_ITEM_COUNT; i++) {
                if (GAME_STATE->item_list[i] != NULL) {
                    count_or_index++;
                }
            }
            if ((s16)count_or_index == 0) {
                return NULL;
            }
            count_or_index = (s16)((generate_random_value() & 0xFFFF) % (s16)count_or_index);
            if (GAME_STATE->items[count_or_index].kind == ITEM_KIND_NONE ||
                GAME_STATE->items[count_or_index].kind == ITEM_KIND_FAMILIAR) {
                return NULL;
            }
            if (GAME_STATE->items[count_or_index].flags & ITEM_IN_USE) {
                return NULL;
            }
            item = &GAME_STATE->items[count_or_index];
            *(s32 *)&picket_item_result = *(s32 *)item;
            clear_item_slot(item);
            return &picket_item_result;
        }
        if (target->creature.carried_item.kind == ITEM_KIND_NONE) {
            return NULL;
        }
        if (target->creature.carried_item.flags & ITEM_IN_USE) {
            return NULL;
        }
        *(s32 *)&picket_item_result = *(s32 *)&target->creature.carried_item;
        CLEAR_ITEM_ENTRY(&target->creature.carried_item);
        return &picket_item_result;
    }
    return NULL;
}
