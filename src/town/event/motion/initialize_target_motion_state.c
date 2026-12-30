#include "town/scene/collision.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "town/event/motion.h"

/* Stop the object, turn its collider off, and start its motion toward the shared target with a timer of 7. */
void init_target_motion_state(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion,
                              struct SpriteFrameState *unused_sprite) {
    collider->head.active = 0;
    motion->velocity_x.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_z.v = 0;
    object->state_callback = &update_motion_toward_shared_target;
    object->timer = 7;
}
