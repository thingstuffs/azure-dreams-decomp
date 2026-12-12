#include "common.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"
#include "dungeon/player.h"

/* Set the selected familiar's approach direction. */
void set_familiar_formation_offset(s32 entry_index, s8 value) {
    s32 entry_offset;
    s32 table_base;

    table_base = ((s32)dungeon_actor_ring_anchor);
    entry_offset = (s32) (entry_index << 0x10) >> 0xE;
    ((FamiliarItemSlotView *)(entry_offset + table_base))->familiar->approach_direction = value;
}
