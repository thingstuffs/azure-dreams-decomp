#include "common.h"
#include "shared/object_flags.h"

#include "dungeon/monster/ifrit.h"
#include "shared/object_node.h"

/* Move the peak of Ifrit's defeat effect and increase the pinch by one unit per tick. Mark the strip for removal
 * when time runs out. */
void update_ifrit_strip_peak_and_pinch(IfritStripEffectBody *motion) {
    motion->profile_peak.v += motion->profile_velocity;
    motion->profile_velocity += motion->profile_accel;
    motion->profile_accel += -0xC000;
    motion->pinch_offset.v += 0x10000;
    motion->remaining_ticks--;
    if (motion->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}
