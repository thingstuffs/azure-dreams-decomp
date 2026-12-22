#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"

/* Decrement the record count and set record and global flags when it reaches zero. */
void expire_ribbon_segment(RibbonSegmentBody *segment) {
    segment->ticks_left--;
    if ((s16)segment->ticks_left <= 0) {
        NODE_HEADER(segment)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
