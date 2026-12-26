#include "town/scene/object.h"
#include "town/scene/list_setup.h"
#include "common.h"
#include "slus.h"
#include "town/event/state.h"
#include "town/scene.h"
#include "shared/sprite_source.h"
#include "town/person/falling_effect_data.h"
#include "town/data.h"
#include "shared/item_ids.h"
void initialize_falling_object_sprite(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, falling_object_sprite_sources, 0);
    init_scene_list_node(&object->collider.head, position, &common_object_bounds);
    initialize_optional_object_state(object, position, sprite, common_object_state_handlers);
    object->item.kind = ITEM_KIND_TOWN_ITEM;
    object->item.subtype = ITEM_EYE_GLASSES;
}
