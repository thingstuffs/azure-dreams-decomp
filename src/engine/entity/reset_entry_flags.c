#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "engine/entity.h"
#include "shared/dungeon_floor.h"

/* Reset global state and clear flags in the primary and secondary entry arrays. */
void reset_entry_flags(void) {
    GameState *state = GAME_STATE;
    s32 i;

    state->ending_requested = 0;
    state->dungeon_mode_state = DUNGEON_MODE_STORY;
    state->carry.familiar_items[0] = 0xFF;
    state->carry.familiar_items[1] = 0xFF;
    state->carry.player.f4C = 0xFF;
    state->carry.player.f4D = 0xFF;
    for (i = 0; i < 20; i++) {
        state->items[i].flags &= ~(ITEM_UNIDENTIFIED | ITEM_IN_USE);
        state->item_monsters[i].flags14 &= ~0x4000;
    }
    state = GAME_STATE;
    for (i = 0; i < 64; i++) {
        state->town_monsters[i].flags14 &= ~0x4000;
    }
}
