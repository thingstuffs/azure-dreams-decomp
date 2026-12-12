#include "common.h"
#include "shared/game_state.h"
#include "engine/entity.h"

/* Replace state 0x39 with 2 in entries tagged 0x13 and their linked records. */
void reset_tagged_entry_states(void) {
    s32 slot;
    GameState *state;
    u32 packed_index;
    s32 match_tag;
    s32 old_state;
    s32 new_state;
    u32 record_index;

    /* BYTES: local/global alloc priority: the loop note adds loop-weighted refs (REG_N_REFS) to a value; unwrap swaps callee-saved registers. */
    do {
        slot = 0x3F;
    } while (0);
    state = GAME_STATE;
    match_tag = 0x13;
    old_state = 0x39;
    new_state = 2;
    for (; slot >= 0; slot--) {
        if (state->town_monster_entries[slot].kind == match_tag && state->town_monster_entries[slot].subtype == old_state) {
            packed_index = state->town_monster_entries[slot].flags;
            state->town_monster_entries[slot].subtype = new_state;
            record_index = packed_index & 0x3F;
            ((u8 *)state->town_monsters)[record_index * sizeof(TownSlotSnapshot) + 0x13] = new_state;
        }
    }

    slot = 0x13;
    state = GAME_STATE;
    match_tag = slot;
    old_state = 0x39;
    new_state = 2;
    for (slot = slot; slot >= 0; slot--) {
        if (state->items[slot].kind == match_tag && state->items[slot].subtype == old_state) {
            state->items[slot].subtype = new_state;
        }
        if (state->carry.items[slot].kind == match_tag && state->carry.items[slot].subtype == old_state) {
            packed_index = state->carry.items[slot].flags;
            state->carry.items[slot].subtype = new_state;
            record_index = packed_index & 0x1F;
            ((u8 *)state->carry.familiar_records)[record_index * sizeof(state->carry.familiar_records[0]) + 0x13] = new_state;
        }
    }
}
