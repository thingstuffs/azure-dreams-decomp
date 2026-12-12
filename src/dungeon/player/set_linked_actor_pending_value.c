#include "common.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"
#include "dungeon/player.h"

/* Store the value with bit 15 set in the indexed entry's linked record. */
void set_linked_actor_pending_value(s32 entry_index, s32 value) {
    s32 entry_offset;
    s32 table_base;

    table_base = ((s32)dungeon_actor_ring_anchor);
    entry_offset = (s32) (entry_index << 0x10) >> 0xE;
    ((FamiliarItemSlotView *)(entry_offset + table_base))->familiar->action_flags = (s16) (value | 0x8000);
}
