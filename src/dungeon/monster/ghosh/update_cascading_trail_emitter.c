#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/object_node.h"

/* Spawns a rising trail emitter on even counts, counts down and removes itself when the count runs out. */
void update_cascading_trail_emitter(GhoshTrailEmitterBody *body) {
    if (!(body->remaining_ticks & 1)) {
        spawn_rising_trail_emitter();
    }
    body->remaining_ticks--;
    if (body->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
