#include "common.h"
#include "shared/town_object.h"
#include "town/event/motion.h"
#include "town/scene/collision.h"
#include "town/event.h"

/*
 * Marks the collider active and installs the surface motion update as the object's state callback.
 */
void set_actor_motion_state(TownObjectRecord *object, struct SceneCollider *collider,
                            struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    collider->active = 1;
    object->state_callback = update_actor_surface_motion;
}
