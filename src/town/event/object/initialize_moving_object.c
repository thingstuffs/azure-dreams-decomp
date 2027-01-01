#include "common.h"
#include "shared/town_object.h"
#include "town/scene/object.h"
#include "town/event/object.h"

#include "town/system/collision/unlink_scene_list_node.h"
#include "shared/town_state.h"
#include "town/event/motion.h"
#include "town/scene/list_setup.h"
struct Motion;

/* Turn on the object's collision, move its collider to the end of the scene list and give the context
 * update_actor_with_controlled_motion. */
void init_moving_object(TownObjectRecord *state_owner, TownObjectRecord *object) {
    object->collider.head.active = 1;
    state_owner->state_callback = update_actor_with_controlled_motion;
    unlink_scene_list_node(&object->collider.head);
    append_scene_list_node(&object->collider.head);
}
