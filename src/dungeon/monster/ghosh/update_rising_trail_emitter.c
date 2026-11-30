#include "common.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/entity.h"




void spawn_jittered_trail_particle(ObjectNodeHeader *, s32, s16, s16); /* extern */

/* Advance the countdown, update every other tick, and flag completion when it expires. */
#include "dungeon/monster/ghosh.h"

void update_rising_trail_emitter(void *record_data, ObjectPosition *state) {
    GhoshTrailEmitterBody *body = record_data;
    u16 ticks_left;

    state->z.unsigned_parts.integer = (u16) (state->z.unsigned_parts.integer - 4);
    if (!(body->remaining_ticks & 1)) {
        spawn_jittered_trail_particle(NODE_HEADER(record_data), 0x8080, 8, 0);
    }
    ticks_left = body->remaining_ticks - 1;
    body->remaining_ticks = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(body)->flags = (u16) (NODE_HEADER(body)->flags | 0x8000);
        object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}
