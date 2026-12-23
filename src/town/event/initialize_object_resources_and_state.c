#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/event/state.h"
#include "town.h"
#include "town/data.h"


/*
 * Sets state data D_800F8C80 and object data D_800D0710, initializes the town resource table
 * entries, and binds optional state common_object_state_handlers.
 */
void initialize_object_resources_and_state(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->source = town_resource_sprite_source;
    object->animation_tables.bands = &town_resource_animation_tables;
    init_scene_list_node(&object->collider.head, position, &town_object_resource_table);
    initialize_optional_object_state(object, position, sprite, common_object_state_handlers);
}
