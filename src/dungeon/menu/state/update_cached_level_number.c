#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Processes a change in the global state value and updates the cached value. */
void update_cached_level_number(DungeonMenuSetupBody *cachedState, MenuDisplayNode *unused_node) {
    u8 currentValue;
    ActorRecord **globalStateSlot;

    globalStateSlot = &primary_actor_record;
    currentValue = (*globalStateSlot)->creature.level;
    if (currentValue != cachedState->cached_level) {
        draw_hud_number_tall(currentValue, cachedState->cached_level, 2, 0x18A, 0x190, 0);
        cachedState->cached_level = (*globalStateSlot)->creature.level;
    }
}
