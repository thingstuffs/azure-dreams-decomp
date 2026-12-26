#include "common.h"
#include "town/scene/collision.h"
#include "shared/object_node.h"
#include "town/player/position.h"
#include "town/scene/motion.h"
#include "sdk/libgte.h"
#include "town/event/motion.h"
#include "dungeon/actor_callbacks_api.h"
#include "town/player/record.h"



/* Throws the carried object along the heading of the player and upwards; from then on update_falling_motion moves it. */
void throw_carried_object(TownObjectRecord *owner, MovingCollider *collider, ObjectPosition *motion) {
    TownPlayerRecord *global_state = &scene_object_payload_alias;
    s32 source_z;
    s32 *x_velocity = &motion->velocity_x.v;

    collider->head.active = 1;
    *x_velocity = rsin(global_state->facing) << 6;
    motion->velocity_y.v = rcos(global_state->facing) << 6;
    motion->velocity_z.v = WORLD_UNITS(-14);
    source_z = NODE_HEADER(global_state)->position->velocity_z.v;
    if (source_z < 0) {
        motion->velocity_z.v = source_z + (-0xE0000);
    }
    add_motion_deltas_to_position(motion);
    resolve_collider_overlaps(collider, motion);
    owner->state_callback = update_falling_motion;
}
