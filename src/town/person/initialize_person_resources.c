#include "common.h"
#include "town/person/object_setup.h"
#include "town/event/object_setup.h"
#include "town/scene/list_setup.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person.h"
#include "town/event/state.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/person/object.h"

/* Set up a person: a mode 2 collider, state handlers, animations and update_person_object as its update. */
void init_person_resources(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    init_scene_collider_face_and_stand(&object->collider.head, position, &town_object_collision_bounds);
    init_optional_object_state(object, position, sprite, person_resource_state_handlers);
    set_direction_animations(object, sprite, person_resource_heading_entries);
    NODE_HEADER(object)->update_callback = update_person_object;
}
