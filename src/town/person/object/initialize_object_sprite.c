#include "common.h"
#include "town/person/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/scene/list_setup.h"
#include "slus.h"
#include "town/person/object.h"
#include "town/event/state.h"
struct Dst;
struct Elem;
#include "town/data.h"
#include "shared/item_ids.h"


/* Set up the object with the common sprite, collision bounds and handlers and mark it as the town item Chappie. */
void init_chappie_town_item(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &common_object_sprite_sources, 0);
    init_scene_list_node(&object->collider.head, position, &common_object_bounds);
    initialize_optional_object_state(object, position, sprite, common_object_state_handlers);
    object->item.kind = ITEM_KIND_TOWN_ITEM;
    object->item.subtype = ITEM_CHAPPIE;
}
