#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/data.h"


// Assigns the state's data table and invokes the shared handlers.
void initialize_object_state_from_selector(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->source = selector_object_sprite_source;
    init_scene_node_mode_3(&object->collider.head, position, &town_object_resource_table);
    initialize_optional_object_state(object, position, sprite, 0);
}
