#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Redraw and cache the player's level when it changes. */
void update_cached_level_number(DungeonMenuSetupBody *cachedState, MenuDisplayNode *unused_node) {
    u8 level;
    ActorRecord **primary_actor_slot;

    primary_actor_slot = &primary_actor_record;
    level = (*primary_actor_slot)->creature.level;
    if (level != cachedState->cached_level) {
        draw_hud_number_tall(level, cachedState->cached_level, 2, 0x18A, 0x190, HUD_NUMBER_PAD_SEPARATE);
        cachedState->cached_level = (*primary_actor_slot)->creature.level;
    }
}
