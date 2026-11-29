#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "dungeon/effect/particle.h"

/* Decrement the record count and set record and global flags when it reaches zero. */
void expire_ribbon_segment(RibbonSegmentBody *segment) {
    u16 remaining_count;

    remaining_count = segment->ticks_left - 1;
    segment->ticks_left = remaining_count;
    if ((remaining_count << 0x10) <= 0) {
        NODE_HEADER(segment)->flags |= NODE_REMOVE;
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
