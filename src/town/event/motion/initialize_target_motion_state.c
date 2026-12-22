#include "town/scene/collision.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/event/motion.h"

/* Clear status and values, then initialize the state's data pointer and mode. */
void initialize_target_motion_state(TownObjectRecord *object, struct MovingCollider *status, ObjectPosition *motion, struct SpriteFrameState *unused_sprite) {
    status->head.active = 0;
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    object->state_callback = &update_motion_toward_shared_target;
    object->timer = 7;
}
