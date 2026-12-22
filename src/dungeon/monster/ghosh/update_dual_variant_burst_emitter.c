#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "dungeon/monster/ghosh.h"


/* Advance record values, perform six updates, and flag an expired counter. */
void update_dual_variant_burst_emitter(GhoshOverheadBurstBody *record_data, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *base_addr;

    base_addr = NODE_HEADER(record_data);
    position->x.w.i += 0x10;
    sprite->angle_z += 0x1F4;
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 1);
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 1);
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 1);
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 2);
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 2);
    spawn_jittered_trail_particle((base_addr), 0x8080, 0x1C, 2);
    record_data->countdown.remaining_ticks--;
    if ((s16)record_data->countdown.remaining_ticks <= 0) {
        NODE_HEADER(record_data)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
