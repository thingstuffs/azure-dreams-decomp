#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/actor_property_flags.h"

/* Returns the game to story mode and clears carried slots, item unidentified and in use flags and a monster flag. */
void reset_story_mode_and_item_flags(void) {
    GameState *state = GAME_STATE;
    s32 i;

    state->ending_requested = 0;
    state->dungeon_mode_state = DUNGEON_MODE_STORY;
    state->carry.familiar_items[COLLAR_SLOT_RED] = CARRY_INDEX_NONE;
    state->carry.familiar_items[COLLAR_SLOT_BLUE] = CARRY_INDEX_NONE;
    state->carry.player.weapon_index = CARRY_INDEX_NONE;
    state->carry.player.shield_index = CARRY_INDEX_NONE;
    for (i = 0; i < CARRIED_ITEM_COUNT; i++) {
        state->items[i].flags &= ~(ITEM_UNIDENTIFIED | ITEM_IN_USE);
        state->item_monsters[i].property_flags &= ~ACTOR_PARTY_MEMBER;
    }
    state = GAME_STATE;
    for (i = 0; i < TOWN_MONSTER_COUNT; i++) {
        state->town_monsters[i].property_flags &= ~ACTOR_PARTY_MEMBER;
    }
}
