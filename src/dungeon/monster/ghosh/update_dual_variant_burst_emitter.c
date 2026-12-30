#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "dungeon/monster/ghosh.h"

/* Moves and turns the emitter, spawns six trail particles each update and removes it when its count runs out. */
void update_dual_variant_burst_emitter(GhoshOverheadBurstBody *body, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    ObjectNodeHeader *emitter_node;

    emitter_node = NODE_HEADER(body);
    position->x.w.i += 16;
    sprite->angle_z += 0x1F4;
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_FALL);
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_FALL);
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_FALL);
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_RISE);
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_RISE);
    spawn_jittered_trail_particle((emitter_node), COLOR_NEUTRAL_RED_GREEN, 0x1C, GHOSH_TRAIL_RISE);
    body->countdown.remaining_ticks--;
    if (body->countdown.remaining_ticks <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
