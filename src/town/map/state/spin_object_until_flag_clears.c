#include "town/map/state_callbacks_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "engine/node.h"
#include "town/map/state.h"
#include "town/map/effect.h"
#include "shared/direction.h"

/* Mark inactive objects or advance their wrapped 12-bit state value. */
void spin_object_until_flag_clears(TownObjectRecord *object, ObjectPosition *unused_position,
                                   SpriteFrameState *sprite) {
    s32 raw_angle;
    if (object->spawn_entry->active == 0) {
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }

    sprite->angle_z += object->parent->work_97;
    raw_angle = sprite->angle_z;
    sprite->angle_z = raw_angle & ANGLE_MASK;
}
