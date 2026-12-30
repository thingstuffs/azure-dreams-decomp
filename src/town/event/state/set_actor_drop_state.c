#include "town/scene/collision.h"
#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/event/state.h"
#include "town/event/motion.h"
/* Starts a fall: marks the collider active and hands the object over to update_motion_and_handle_terrain_contact. */
void set_actor_drop_state(TownObjectRecord *object, struct MovingCollider *collider,
                          struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    collider->head.active = 1;
    object->state_callback = &update_motion_and_handle_terrain_contact;
}
