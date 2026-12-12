#include "dungeon/player.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "m2c_compat.h"
#include "dungeon/player/motion.h"

/* Store the value scaled by 512 in the indexed object's field. */
void set_linked_actor_octant_facing(s32 index, s32 value) {
    s32 entry_offset;
    s32 table_base;

    table_base = ((s32)dungeon_actor_ring_anchor);
    entry_offset = (s32) (index << 0x10) >> 0xE;
    ((FamiliarItemSlotView *)(entry_offset + table_base))->familiar->facing = (value << 9);
}
