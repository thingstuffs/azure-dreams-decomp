#include "shared/item_ids.h"
#include "common.h"
#include "town/person/object_setup.h"
#include "town/scene/list_setup.h"
#include "town/event/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "engine/menu.h"
#include "town/person.h"
#include "town/scene.h"
#include "town/event/state.h"


/* Give the Fire Ball its item sprite, a mode 3 collider with common_object_bounds and an idle state callback. */
void init_fire_ball_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    sprite->source = lookup_item_category_mapped_value(ITEM_KIND_BALL, ITEM_FIRE_BALL);
    init_scene_node_mode_3(&object->collider.head, position, &common_object_bounds);
    initialize_optional_object_state(object, position, sprite, 0);
}
