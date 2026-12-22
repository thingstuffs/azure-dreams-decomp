#include "town/scene/object.h"
#include "town/scene/list_setup.h"
#include "common.h"
#include "slus.h"
#include "town/event/state.h"
#include "town/scene.h"
#include "shared/sprite_source.h"
#include "town/person/falling_effect_data.h"
#include "town/data.h"
void initialize_falling_object_sprite(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, falling_object_sprite_sources, 0);
    init_scene_list_node(&object->collider.head, context, &common_object_bounds);
    initialize_optional_object_state(object, context, sprite, common_object_state_handlers);
    object->item.kind = 13;
    object->item.subtype = 5;
}
