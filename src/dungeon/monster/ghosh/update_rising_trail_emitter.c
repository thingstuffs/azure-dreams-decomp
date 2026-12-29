#include "common.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"





/* Rise each tick, spawn a trail particle every other tick, and mark itself for removal when the countdown ends. */
#include "dungeon/monster/ghosh.h"

void update_rising_trail_emitter(GhoshTrailEmitterBody *body, ObjectPosition *position) {
    position->z.w.i -= 4;
    if (!(body->remaining_ticks & 1)) {
        spawn_jittered_trail_particle(NODE_HEADER(body), COLOR_NEUTRAL_RED_GREEN, 8, GHOSH_TRAIL_DRIFT);
    }
    body->remaining_ticks--;
    if (body->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
