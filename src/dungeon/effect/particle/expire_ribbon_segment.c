#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"

/* Count down the ribbon segment's lifetime and request removal when it expires. */
void expire_ribbon_segment(RibbonSegmentBody *segment) {
    segment->ticks_left--;
    if ((s16)segment->ticks_left <= 0) {
        NODE_MARK_REMOVE(segment);
    }
}
