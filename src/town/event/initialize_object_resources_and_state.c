#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/event/state.h"
#include "town.h"
#include "town/data.h"


/* Sets up a town resource object: its sprite, height band tables, collision bounds and common state handlers. */
void initialize_object_resources_and_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->source = town_resource_sprite_source;
    object->animation_tables.bands = &town_resource_animation_tables;
    init_scene_list_node(&object->collider.head, position, &town_object_collision_bounds);
    initialize_optional_object_state(object, position, sprite, common_object_state_handlers);
}
