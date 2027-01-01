#include "common.h"
#include "shared/dungeon_item_entries.h"

#include "dungeon/level.h"
#include "shared/dir_step.h"
#include "shared/direction.h"

/* Reveal a hidden trap on the next tile in the direction, unless it stays hidden. Return its index, or -1 if nothing
 * was revealed. */
s32 reveal_hidden_trap_in_direction(s32 origin_x, s32 origin_y, u32 direction, s16 ground_height) {
    s32 offset_index;
    s16 record_index;
    DungeonItemEntry *table;
    DungeonItemEntry *record;
    u8 flags;

    offset_index = (direction >> DIRECTION_SHIFT) & DIRECTION_MASK;
    record_index = find_floor_object_at_tile_and_height(
        dir_step_x[offset_index] + origin_x,
        dir_step_y[offset_index] + origin_y, ground_height);
    if (record_index >= 0) {
        table = floor_objects;
        record = table + record_index;
        flags = record->flags;
        if (!(flags & TRAP_STAYS_HIDDEN)) {
            if (flags & TRAP_HIDDEN) {
                record->flags = flags & ~TRAP_HIDDEN;
                return record_index;
            }
        }
    }
    return -1;
}
