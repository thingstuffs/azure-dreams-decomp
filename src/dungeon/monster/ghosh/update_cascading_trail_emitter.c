#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/object_node.h"

/* Decrement the record counter, calling the update on even counts and setting flags at zero. */
void update_cascading_trail_emitter(GhoshTrailEmitterBody *record_data) {
    if (!(record_data->remaining_ticks & 1)) {
        spawn_rising_trail_emitter();
    }
    record_data->remaining_ticks--;
    if (record_data->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(record_data);
    }
}
