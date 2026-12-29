#include "common.h"
#include "town/person/object_setup.h"
#include "town/event/object_setup.h"
#include "town/scene/list_setup.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person.h"
#include "town/event/state.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/person/object.h"



/* Set up a person: a mode 2 collider, state handlers, animations and update_person_object as its update. */
void initialize_person_resources(TownObjectRecord *object, ObjectPosition *transform, SpriteFrameState *anim_state) {
    init_scene_node_mode_2(&object->collider.head, transform, &town_object_collision_bounds);
    initialize_optional_object_state(object, transform, anim_state, person_resource_state_handlers);
    set_direction_animations(object, anim_state, person_resource_heading_entries);
    NODE_HEADER(object)->update_callback = update_person_object;
}
